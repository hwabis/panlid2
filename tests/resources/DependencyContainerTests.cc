#include "panlid2/resources/DependencyContainer.hh"
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using namespace panlid2;

TEST_CASE("Get returns what was cached", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer deps;
    deps.Cache<int>(value);

    CHECK(&deps.Get<int>() == &value);
}

TEST_CASE("Get throws when missing", "[DependencyContainer]") {
    DependencyContainer deps;

    CHECK_THROWS_AS(deps.Get<int>(), std::runtime_error);
}

TEST_CASE("Lookup is keyed by the exact type", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer deps;
    deps.Cache<int>(value);

    CHECK_THROWS_AS(deps.Get<long>(), std::runtime_error);
}

TEST_CASE("A child falls back to its parent", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer parent;
    parent.Cache<int>(value);
    DependencyContainer child{&parent};

    CHECK(&child.Get<int>() == &value);
}

TEST_CASE("A child shadows its parent", "[DependencyContainer]") {
    int parentValue = 1;
    int childValue = 2;
    DependencyContainer parent;
    parent.Cache<int>(parentValue);
    DependencyContainer child{&parent};
    child.Cache<int>(childValue);

    CHECK(&child.Get<int>() == &childValue);
    CHECK(&parent.Get<int>() == &parentValue);
}

TEST_CASE("Caching in a child does not change the parent", "[DependencyContainer]") {
    int value = 7;
    DependencyContainer parent;
    DependencyContainer child{&parent};
    child.Cache<int>(value);

    CHECK_THROWS_AS(parent.Get<int>(), std::runtime_error);
}
