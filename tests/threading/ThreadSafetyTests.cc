#include "panlid2/threading/ThreadSafety.hh"
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <exception>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>

using namespace panlid2;
using Catch::Matchers::ContainsSubstring;

namespace {

std::optional<std::string> RunOnFreshThread(const std::function<void()>& body) {
    std::optional<std::string> error;

    std::thread thread([&] {
        try {
            body();
        } catch (const std::exception& e) {
            error = e.what();
        }
    });
    thread.join();

    return error;
}

} // namespace

TEST_CASE("The test thread counts as the update thread", "[ThreadSafety]") {
    REQUIRE_NOTHROW(EnsureUpdateThread());
}

TEST_CASE("A new thread is not the update thread", "[ThreadSafety]") {
    const auto error = RunOnFreshThread([] { EnsureUpdateThread(); });

    REQUIRE(error.has_value());
}

TEST_CASE("The error tells the caller how to fix it", "[ThreadSafety]") {
    const auto error = RunOnFreshThread([] { EnsureUpdateThread(); });

    REQUIRE(error.has_value());
    REQUIRE_THAT(*error, ContainsSubstring("update thread"));
    REQUIRE_THAT(*error, ContainsSubstring("Scheduler::Add"));
}

TEST_CASE("A scope makes its own thread the update thread until it ends", "[ThreadSafety]") {
    REQUIRE_FALSE(RunOnFreshThread([] {
        UpdateThreadScope scope;
        EnsureUpdateThread();
    }));

    REQUIRE(RunOnFreshThread([] {
        {
            UpdateThreadScope scope;
        }
        EnsureUpdateThread();
    }));
}

TEST_CASE("A finished inner scope leaves the outer one in effect", "[ThreadSafety]") {
    REQUIRE_FALSE(RunOnFreshThread([] {
        UpdateThreadScope outer;
        {
            UpdateThreadScope inner;
        }
        EnsureUpdateThread();
    }));
}

TEST_CASE("A scope nested inside an already marked thread keeps it marked", "[ThreadSafety]") {
    {
        UpdateThreadScope inner;
    }

    REQUIRE_NOTHROW(EnsureUpdateThread());
}

TEST_CASE("A scope that ends because of an exception still restores the flag", "[ThreadSafety]") {
    REQUIRE(RunOnFreshThread([] {
        try {
            UpdateThreadScope scope;
            throw std::runtime_error("boom");
        } catch (const std::runtime_error&) {
        }
        EnsureUpdateThread();
    }));
}

TEST_CASE("A scope on one thread does not mark another thread", "[ThreadSafety]") {
    std::atomic<bool> holderInScope{false};
    std::atomic<bool> checkerDone{false};
    bool checkerThrew = false;

    std::thread holder([&] {
        UpdateThreadScope scope;
        holderInScope = true;
        while (!checkerDone) {
            std::this_thread::yield();
        }
    });

    std::thread checker([&] {
        while (!holderInScope) {
            std::this_thread::yield();
        }
        try {
            EnsureUpdateThread();
        } catch (const std::exception&) {
            checkerThrew = true;
        }
        checkerDone = true;
    });

    checker.join();
    holder.join();

    REQUIRE(checkerThrew);
}
