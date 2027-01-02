#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <functional>
#include <glm/vec2.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

using EventLog = std::vector<std::string>;

class Recorder : public Container {
  public:
    explicit Recorder(std::string name = {}, EventLog* log = nullptr)
        : name_(std::move(name)), log_(log) {}

    std::function<void(Recorder&)> OnLoad;
    std::function<void(Recorder&)> OnUpdate;

  protected:
    void Load(const DependencyContainer& /*deps*/) override {
        record("load:");
        if (OnLoad) {
            OnLoad(*this);
        }
    }

    void Update() override {
        record("update:");
        if (OnUpdate) {
            OnUpdate(*this);
        }
    }

  private:
    void record(const char* prefix) {
        if (log_ != nullptr) {
            log_->push_back(std::string{prefix} + name_);
        }
    }

    std::string name_;
    EventLog* log_;
};

class DrawnDrawable : public Drawable {
  protected:
    void AddDrawInfo(std::vector<DrawInfo>& info, const glm::mat3& world,
                     glm::vec2 drawSize) const override {
        info.push_back({
            .Quad = ComputeScreenSpaceDrawQuad(world, drawSize),
            .Color = Color,
        });
    }
};

int CountOf(const EventLog& log, const std::string& entry) {
    return static_cast<int>(std::ranges::count(log, entry));
}

std::vector<const Drawable*> ChildrenOf(const Container& container) {
    std::vector<const Drawable*> children;

    for (const Drawable* child : container.GetChildren()) {
        children.push_back(child);
    }

    return children;
}

std::vector<float> DrawnX(Container& root) {
    std::vector<float> xs;
    std::vector<DrawInfo> drawInfo;
    TestAccess::DrawTree(root, drawInfo);

    xs.reserve(drawInfo.size());

    for (const DrawInfo& info : drawInfo) {
        xs.push_back(info.Quad[0].x);
    }

    return xs;
}

void RequireNear(glm::vec2 actual, glm::vec2 expected) {
    REQUIRE_THAT(actual.x, WithinAbs(expected.x, 1e-4));
    REQUIRE_THAT(actual.y, WithinAbs(expected.y, 1e-4));
}

class ScopeContainer : public Container {
  public:
    std::function<void(DependencyContainer&)> OnConfigure;

  protected:
    void ConfigureChildDependencies(DependencyContainer& scope) override {
        if (OnConfigure) {
            OnConfigure(scope);
        }
    }
};

class Probe : public Drawable {
  public:
    int* Seen = nullptr;

  protected:
    void Load(const DependencyContainer& deps) override {
        try {
            Seen = &deps.Get<int>();
        } catch (const std::runtime_error&) {
            Seen = nullptr;
        }
    }
};

} // namespace

TEST_CASE("A child removed from an unloaded container is never loaded", "[Container][AddRemove]") {
    EventLog log;
    Container root;
    auto& child = root.Add<Recorder>("a", &log);

    REQUIRE(root.Remove(child));
    REQUIRE(root.GetChildrenCount() == 0);

    TestAccess::LoadTree(root);
    REQUIRE(log.empty());
}

TEST_CASE("Remove succeeds once and fails the second time", "[Container][AddRemove]") {
    Container root;
    auto& child = root.Add<Drawable>();

    REQUIRE(root.Remove(child));
    REQUIRE(root.GetChildrenCount() == 0);
    REQUIRE_FALSE(root.Remove(child));
}

TEST_CASE("Remove fails for drawables that are not direct children", "[Container][AddRemove]") {
    Container root;
    auto& child = root.Add<Container>();
    auto& grandchild = child.Add<Drawable>();

    Container other;
    auto& foreign = other.Add<Drawable>();

    Drawable stray;

    REQUIRE_FALSE(root.Remove(stray));
    REQUIRE_FALSE(root.Remove(foreign));
    REQUIRE_FALSE(root.Remove(grandchild));

    REQUIRE(root.GetChildrenCount() == 1);
    REQUIRE(child.GetChildrenCount() == 1);
    REQUIRE(other.GetChildrenCount() == 1);
}

TEST_CASE("Clear removes immediate children and leaves their own children alone",
          "[Container][AddRemove]") {
    Container root;
    root.Add<Drawable>();
    auto& nested = root.Add<Container>();
    nested.Add<Drawable>();

    root.Clear();

    REQUIRE(root.GetChildrenCount() == 0);
    REQUIRE(nested.GetChildrenCount() == 1);
    REQUIRE_FALSE(root.Remove(nested));
}

TEST_CASE("Clear is safe on an empty container and when some children are already removed",
          "[Container][AddRemove]") {
    Container root;
    root.Clear();
    REQUIRE(root.GetChildrenCount() == 0);

    auto& first = root.Add<Drawable>();
    root.Add<Drawable>();
    REQUIRE(root.Remove(first));

    root.Clear();
    REQUIRE(root.GetChildrenCount() == 0);
}

TEST_CASE("Destroy removes a drawable from its parent", "[Container][AddRemove]") {
    Container root;
    auto& child = root.Add<Drawable>();

    child.Destroy();
    REQUIRE(root.GetChildrenCount() == 0);

    // Destroying twice does nothing more.
    child.Destroy();
    REQUIRE(root.GetChildrenCount() == 0);
}

TEST_CASE("Destroy on a drawable without a parent does nothing", "[Container][AddRemove]") {
    Drawable lone;
    REQUIRE_NOTHROW(lone.Destroy());
}

TEST_CASE("A drawable can Destroy itself during its own Update", "[Container][AddRemove]") {
    EventLog log;
    Container root;
    auto& child = root.Add<Recorder>("a", &log);
    child.OnUpdate = [](Recorder& self) { self.Destroy(); };
    TestAccess::LoadTree(root);

    TestAccess::UpdateTree(root);
    TestAccess::UpdateTree(root);

    REQUIRE(CountOf(log, "update:a") == 1);
    REQUIRE(root.GetChildrenCount() == 0);
}

TEST_CASE("Add returns the child and children keep insertion order", "[Container][AddRemove]") {
    Container root;

    auto& a = root.Add<Drawable>();
    auto& b = root.Add<Drawable>();
    auto& c = root.Add<Drawable>();

    REQUIRE(a.GetParent() == &root);

    const std::vector<const Drawable*> expected{&a, &b, &c};
    REQUIRE(ChildrenOf(root) == expected);
}

TEST_CASE("Loading a tree loads every drawable once, parents first", "[Container][Load]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    a.Add<Recorder>("a1", &log);
    a.Add<Recorder>("a2", &log);
    root.Add<Recorder>("b", &log);

    TestAccess::LoadTree(root);

    const EventLog expected{"load:a", "load:a1", "load:a2", "load:b"};
    REQUIRE(log == expected);

    // A second load does nothing.
    TestAccess::LoadTree(root);
    REQUIRE(log == expected);
}

TEST_CASE("Adding a tree to a loaded container loads it immediately", "[Container][Load]") {
    EventLog log;
    Container root;
    TestAccess::LoadTree(root);

    auto subtree = std::make_unique<Recorder>("p", &log);
    subtree->Add<Recorder>("c", &log);
    auto& added = root.Add(std::move(subtree));

    const EventLog expected{"load:p", "load:c"};
    REQUIRE(log == expected);
    REQUIRE(added.IsLoaded());
}

TEST_CASE("Adding a tree to an unloaded container waits for the container to load",
          "[Container][Load]") {
    EventLog log;
    Container root;

    auto& p = root.Add<Recorder>("p", &log);
    p.Add<Recorder>("c", &log);

    REQUIRE(log.empty());
    REQUIRE_FALSE(p.IsLoaded());

    TestAccess::LoadTree(root);

    const EventLog expected{"load:p", "load:c"};
    REQUIRE(log == expected);
}

TEST_CASE("A child added inside its parent's Load is loaded once, after that Load returns",
          "[Container][Load]") {
    EventLog log;
    Container root;
    auto& parent = root.Add<Recorder>("p", &log);
    parent.OnLoad = [&log](Recorder& self) {
        self.Add<Recorder>("inner", &log);
        log.emplace_back("end-of-p-load");
    };

    TestAccess::LoadTree(root);

    const EventLog expected{"load:p", "end-of-p-load", "load:inner"};
    REQUIRE(log == expected);
}

TEST_CASE("Update runs parents first, children in insertion order, once each",
          "[Container][Update]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    a.Add<Recorder>("a1", &log);
    a.Add<Recorder>("a2", &log);
    root.Add<Recorder>("b", &log);
    TestAccess::LoadTree(root);
    log.clear();

    TestAccess::UpdateTree(root);

    const EventLog expected{"update:a", "update:a1", "update:a2", "update:b"};
    REQUIRE(log == expected);
}

TEST_CASE("Removing a sibling during Update", "[Container][Update]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    auto& b = root.Add<Recorder>("b", &log);
    auto& c = root.Add<Recorder>("c", &log);
    TestAccess::LoadTree(root);
    log.clear();

    SECTION("a later sibling never updates that frame") {
        a.OnUpdate = [&](Recorder&) { root.Remove(c); };

        TestAccess::UpdateTree(root);

        const EventLog expected{"update:a", "update:b"};
        REQUIRE(log == expected);
    }

    SECTION("an earlier sibling has already updated, and is gone next frame") {
        b.OnUpdate = [&](Recorder&) { root.Remove(a); };

        TestAccess::UpdateTree(root);
        const EventLog first{"update:a", "update:b", "update:c"};
        REQUIRE(log == first);

        log.clear();
        TestAccess::UpdateTree(root);
        const EventLog second{"update:b", "update:c"};
        REQUIRE(log == second);
    }
}

TEST_CASE("A removed child gets no more updates", "[Container][Update]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    root.Add<Recorder>("b", &log);
    TestAccess::LoadTree(root);
    log.clear();

    REQUIRE(root.Remove(a));
    TestAccess::UpdateTree(root);
    TestAccess::UpdateTree(root);

    REQUIRE(CountOf(log, "update:a") == 0);
    REQUIRE(CountOf(log, "update:b") == 2);
}

TEST_CASE("Clear and Add in the same update keep only the new child", "[Container][Update]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    root.Add<Recorder>("b", &log);
    a.OnUpdate = [&](Recorder&) {
        root.Clear();
        root.Add<Recorder>("n", &log);
    };
    TestAccess::LoadTree(root);

    TestAccess::UpdateTree(root);
    REQUIRE(root.GetChildrenCount() == 1);

    log.clear();
    TestAccess::UpdateTree(root);
    const EventLog expected{"update:n"};
    REQUIRE(log == expected);
}

TEST_CASE("A child added during Update is loaded and updated in the same frame",
          "[Container][Update]") {
    EventLog log;
    Container root;
    auto& a = root.Add<Recorder>("a", &log);
    a.OnUpdate = [&](Recorder&) {
        if (root.GetChildrenCount() == 1) {
            root.Add<Recorder>("n", &log);
        }
    };
    TestAccess::LoadTree(root);
    log.clear();

    TestAccess::UpdateTree(root);

    const EventLog expected{"update:a", "load:n", "update:n"};
    REQUIRE(log == expected);
}

TEST_CASE("Drawing goes parent first and then children in insertion order", "[Container][Draw]") {
    Container root;
    root.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {10, 0}; });
    root.Add<Container>([](Container& c) {
        c.Position = {100, 0};
        c.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {1, 0}; });
    });
    root.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {30, 0}; });
    TestAccess::LoadTree(root);

    const std::vector<float> expected{10.0F, 101.0F, 30.0F};
    REQUIRE(DrawnX(root) == expected);
}

TEST_CASE("A removed child is not drawn and the rest keep their order", "[Container][Draw]") {
    Container root;
    root.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {10, 0}; });
    auto& middle = root.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {20, 0}; });
    root.Add<DrawnDrawable>([](DrawnDrawable& d) { d.Position = {30, 0}; });
    TestAccess::LoadTree(root);

    REQUIRE(root.Remove(middle));

    const std::vector<float> expected{10.0F, 30.0F};
    REQUIRE(DrawnX(root) == expected);
}

TEST_CASE("Inside the configure lambda the parent and screen position already work",
          "[Container][Configure]") {
    Container root;
    root.Position = {10, 20};

    const Container* seenParent = nullptr;
    glm::vec2 seenScreen{};
    root.Add<Drawable>([&](Drawable& b) {
        b.Position = {5, 5};
        seenParent = b.GetParent();
        seenScreen = b.ToScreenSpace();
    });

    REQUIRE(seenParent == &root);
    RequireNear(seenScreen, {15, 25});
}

TEST_CASE("A configure lambda that throws leaves the container unchanged",
          "[Container][Configure]") {
    Container root;
    TestAccess::LoadTree(root);

    REQUIRE_THROWS_AS(root.Add<Drawable>([](Drawable&) { throw std::runtime_error("boom"); }),
                      std::runtime_error);

    REQUIRE(root.GetChildrenCount() == 0);
}

TEST_CASE("A configure lambda can Destroy the child it is configuring", "[Container][Configure]") {
    Container root;
    TestAccess::LoadTree(root);

    auto& child = root.Add<Drawable>([](Drawable& b) { b.Destroy(); });

    REQUIRE(root.GetChildrenCount() == 0);

    TestAccess::UpdateTree(root);
    REQUIRE(root.GetChildrenCount() == 0);
}

TEST_CASE("Grandchildren added inside a configure lambda load with their parent",
          "[Container][Configure]") {
    EventLog log;

    SECTION("when the outer container is not loaded yet") {
        Container root;
        root.Add<Container>([&](Container& c) { c.Add<Recorder>("g", &log); });
        REQUIRE(log.empty());

        TestAccess::LoadTree(root);
        const EventLog expected{"load:g"};
        REQUIRE(log == expected);
    }

    SECTION("when the outer container is already loaded") {
        Container root;
        TestAccess::LoadTree(root);

        root.Add<Container>([&](Container& c) {
            c.Add<Recorder>("g", &log);
            REQUIRE(log.empty());
        });

        const EventLog expected{"load:g"};
        REQUIRE(log == expected);
    }
}

TEST_CASE("Children see what their container caches", "[Container][Dependencies]") {
    int value = 1;
    auto root = std::make_unique<ScopeContainer>();
    root->OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(value); };
    auto& probe = root->Add<Probe>();

    TestAccess::LoadTree(*root);

    CHECK(probe.Seen == &value);
}

TEST_CASE("Grandchildren see it too", "[Container][Dependencies]") {
    int value = 1;
    auto root = std::make_unique<ScopeContainer>();
    root->OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(value); };
    auto& middle = root->Add<Container>();
    auto& probe = middle.Add<Probe>();

    TestAccess::LoadTree(*root);

    CHECK(probe.Seen == &value);
}

TEST_CASE("Siblings of the caching container do not see it", "[Container][Dependencies]") {
    int value = 1;
    auto root = std::make_unique<Container>();
    auto& scoped = root->Add<ScopeContainer>();
    scoped.OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(value); };
    auto& inside = scoped.Add<Probe>();
    auto& outside = root->Add<Probe>();

    TestAccess::LoadTree(*root);

    CHECK(inside.Seen == &value);
    CHECK(outside.Seen == nullptr);
}

TEST_CASE("The nearest container's value wins", "[Container][Dependencies]") {
    int outer = 1;
    int inner = 2;
    auto root = std::make_unique<ScopeContainer>();
    root->OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(outer); };
    auto& nested = root->Add<ScopeContainer>();
    nested.OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(inner); };
    auto& deep = nested.Add<Probe>();
    auto& shallow = root->Add<Probe>();

    TestAccess::LoadTree(*root);

    CHECK(deep.Seen == &inner);
    CHECK(shallow.Seen == &outer);
}

TEST_CASE("A child added after load sees the scope", "[Container][Dependencies]") {
    int value = 1;
    auto root = std::make_unique<ScopeContainer>();
    root->OnConfigure = [&](DependencyContainer& scope) { scope.Cache<int>(value); };
    TestAccess::LoadTree(*root);

    auto& late = root->Add<Probe>();

    CHECK(late.Seen == &value);
}

TEST_CASE("Children see the host's dependencies", "[Container][Dependencies]") {
    int value = 1;
    DependencyContainer hostDeps;
    hostDeps.Cache<int>(value);
    auto root = std::make_unique<Container>();
    auto& probe = root->Add<Probe>();

    TestAccess::LoadTree(*root, hostDeps);

    CHECK(probe.Seen == &value);
}
