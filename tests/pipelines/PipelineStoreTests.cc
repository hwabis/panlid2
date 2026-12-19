#include "PipelineStore.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/PipelineKey.hh"
#include <SDL3/SDL_gpu.h>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <thread>
#include <vector>

using namespace panlid2;

namespace {

PipelineDescription Named(const char* name) {
    PipelineDescription d;
    d.Name = name;
    return d;
}

} // namespace

TEST_CASE("Registering the same name twice gives the same key", "[PipelineStore]") {
    PipelineStore store{nullptr, SDL_GPU_TEXTUREFORMAT_INVALID};

    const PipelineKey a = store.Register(Named("snake"));
    const PipelineKey b = store.Register(Named("snake"));

    CHECK(a.Key == b.Key);
}

TEST_CASE("Different names give different keys", "[PipelineStore]") {
    PipelineStore store{nullptr, SDL_GPU_TEXTUREFORMAT_INVALID};

    const PipelineKey a = store.Register(Named("snake"));
    const PipelineKey b = store.Register(Named("glow"));

    CHECK(a.Key != b.Key);
}

TEST_CASE("Unnamed pipelines are never deduplicated", "[PipelineStore]") {
    PipelineStore store{nullptr, SDL_GPU_TEXTUREFORMAT_INVALID};

    const PipelineKey a = store.Register(PipelineDescription{});
    const PipelineKey b = store.Register(PipelineDescription{});

    CHECK(a.Key != b.Key);
}

TEST_CASE("A named pipeline does not match an unnamed one", "[PipelineStore]") {
    PipelineStore store{nullptr, SDL_GPU_TEXTUREFORMAT_INVALID};

    const PipelineKey named = store.Register(Named("snake"));
    const PipelineKey unnamed = store.Register(PipelineDescription{});

    CHECK(named.Key != unnamed.Key);
}

TEST_CASE("Concurrent registrations of one name all get the same key", "[PipelineStore]") {
    PipelineStore store{nullptr, SDL_GPU_TEXTUREFORMAT_INVALID};

    constexpr size_t kThreads = 4;
    constexpr size_t kPerThread = 200;
    std::vector<std::vector<size_t>> keys(kThreads);

    {
        std::vector<std::jthread> threads;
        threads.reserve(kThreads);
        for (size_t t = 0; t < kThreads; ++t) {
            threads.emplace_back([&store, &keys, t] {
                for (size_t i = 0; i < kPerThread; ++i) {
                    keys[t].push_back(store.Register(Named("shared")).Key);
                }
            });
        }
    }

    const size_t expected = keys[0][0];
    for (const auto& perThread : keys) {
        REQUIRE(perThread.size() == kPerThread);
        for (const size_t key : perThread) {
            REQUIRE(key == expected);
        }
    }
}
