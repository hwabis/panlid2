
#include "TestAccess.hh"
#include <catch2/catch_test_macros.hpp>

// todo
TEST_CASE("Add and remove", "[Container]") { REQUIRE(true); }

/*
- add then remove, and the child is gone from GetChildren, and child was never loaded
- removing a non-child fails (drawable from other another container, grandchild, and double remove)
- Clear empties the container
- a drawable can Destroy() itself during Update without crashing
- create container/tree, load. check all drawables Load exactly once, parents first
- same above but for Update
- remove a sibling during Update (if later one, they never Update)
- Clear and Add in same Update cycle
- add children, remove one, draw parent. check draw correct order and removed child is never drawn
- create container, load, add a tree. tree should be immediately loaded
- create container, add a tree. tree should not be loaded until container load
- In Add(Configure&& configure) callback, immediately check parent is not nullptr and ToScreenSpace
 */
