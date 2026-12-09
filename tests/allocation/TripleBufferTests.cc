#include "panlid2/allocation/TripleBuffer.hh"
#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <thread>

using namespace panlid2;

TEST_CASE("Read before any publish returns nullptr", "[TripleBuffer]") {
    TripleBuffer<int> buf;
    CHECK(buf.Read() == nullptr);
}

TEST_CASE("Writing without Publish is not visible to the reader", "[TripleBuffer]") {
    TripleBuffer<int> buf;
    buf.GetForWrite() = 42;

    CHECK(buf.Read() == nullptr);
}

TEST_CASE("Published data can be read once", "[TripleBuffer]") {
    TripleBuffer<int> buf;
    buf.GetForWrite() = 42;
    buf.Publish();

    int* p = buf.Read();
    REQUIRE(p != nullptr);
    CHECK(*p == 42);

    CHECK(buf.Read() == nullptr);
}

TEST_CASE("Write then read many times, then read returns nullptr", "[TripleBuffer]") {
    TripleBuffer<int> buf;

    for (int i = 0; i < 1000; i++) {
        buf.GetForWrite() = i;
        buf.Publish();

        int* p = buf.Read();
        REQUIRE(p != nullptr);
        CHECK(*p == i);
    }

    CHECK(buf.Read() == nullptr);
}

TEST_CASE("Reader gets the newest of several publishes", "[TripleBuffer]") {
    TripleBuffer<int> buf;

    buf.GetForWrite() = 1;
    buf.Publish();
    buf.GetForWrite() = 2;
    buf.Publish();
    buf.GetForWrite() = 3;
    buf.Publish();

    int* p = buf.Read();
    REQUIRE(p != nullptr);
    CHECK(*p == 3);

    // the older frames were dropped, not queued
    CHECK(buf.Read() == nullptr);
}

TEST_CASE("GetForWrite returns the same slot until Publish", "[TripleBuffer]") {
    TripleBuffer<int> buf;

    int* first = &buf.GetForWrite();
    int* second = &buf.GetForWrite();
    CHECK(first == second);

    buf.Publish();
    CHECK(&buf.GetForWrite() != first);
}

TEST_CASE("Writer never gets the slot the reader is holding", "[TripleBuffer]") {
    TripleBuffer<int> buf;
    buf.GetForWrite() = 7;
    buf.Publish();

    int* held = buf.Read();
    REQUIRE(held != nullptr);

    for (int i = 0; i < 100; i++) {
        int* w = &buf.GetForWrite();
        CHECK(w != held);

        *w = 1000 + i;
        buf.Publish();
    }

    CHECK(*held == 7);
}

TEST_CASE("Consecutive publishes never reuse the slot just published", "[TripleBuffer]") {
    TripleBuffer<int> buf;

    int* previous = &buf.GetForWrite();
    for (int i = 0; i < 100; i++) {
        buf.Publish();
        int* next = &buf.GetForWrite();
        CHECK(next != previous);
        previous = next;
    }
}

TEST_CASE("Frames are never torn across threads", "[TripleBuffer][Threads]") {
    using Frame = std::array<std::uint32_t, 256>;
    constexpr std::uint32_t kFrames = 100000;

    TripleBuffer<Frame> buf;

    std::thread writer([&] {
        for (std::uint32_t seq = 1; seq <= kFrames; seq++) {
            buf.GetForWrite().fill(seq);
            buf.Publish();
        }
    });

    bool bad = false;
    std::uint32_t last = 0;
    while (last < kFrames) {
        const Frame* f = buf.Read();

        if (f == nullptr) {
            std::this_thread::yield();
            continue;
        }

        const std::uint32_t id = (*f)[0];
        std::this_thread::yield(); // "draw": the writer must not touch our slot meanwhile

        bad |= id <= last || !std::ranges::all_of(*f, [id](std::uint32_t v) { return v == id; });
        last = id;
    }

    writer.join();

    CHECK_FALSE(bad);
}

TEST_CASE("Frame stays valid after an empty read", "[TripleBuffer]") {
    TripleBuffer<int> buf;
    buf.GetForWrite() = 42;
    buf.Publish();

    int* p = buf.Read();
    REQUIRE(p != nullptr);
    REQUIRE(buf.Read() == nullptr); // empty read

    buf.GetForWrite() = 1; // writer keeps going
    buf.Publish();
    buf.GetForWrite() = 2;
    buf.Publish();

    CHECK(*p == 42); // still the frame we got
}
