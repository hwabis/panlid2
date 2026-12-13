#include "panlid2/allocation/DependencyContainer.hh"
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using namespace panlid2;

TEST_CASE("Get returns what was cached", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer deps;
    deps.Cache<int>(&value);

    CHECK(&deps.Get<int>() == &value);
    CHECK(deps.GetOptional<int>() == &value);
}

TEST_CASE("GetOptional returns nullptr when missing", "[DependencyContainer]") {
    DependencyContainer deps;

    CHECK(deps.GetOptional<int>() == nullptr);
}

TEST_CASE("Get throws when missing", "[DependencyContainer]") {
    DependencyContainer deps;

    CHECK_THROWS_AS(deps.Get<int>(), std::runtime_error);
}

TEST_CASE("Lookup is keyed by the exact type", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer deps;
    deps.Cache<int>(&value);

    CHECK(deps.GetOptional<long>() == nullptr);
}

TEST_CASE("A child falls back to its parent", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer parent;
    parent.Cache<int>(&value);
    DependencyContainer child{&parent};

    CHECK(child.GetOptional<int>() == &value);
}

TEST_CASE("A child shadows its parent", "[DependencyContainer]") {
    int parentValue = 1;
    int childValue = 2;
    DependencyContainer parent;
    parent.Cache<int>(&parentValue);
    DependencyContainer child{&parent};
    child.Cache<int>(&childValue);

    CHECK(child.GetOptional<int>() == &childValue);
    CHECK(parent.GetOptional<int>() == &parentValue);
}

TEST_CASE("Caching in a child does not change the parent", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer parent;
    DependencyContainer child{&parent};
    child.Cache<int>(&value);

    CHECK(parent.GetOptional<int>() == nullptr);
}
