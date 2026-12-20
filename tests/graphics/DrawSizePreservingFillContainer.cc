#include "panlid2/graphics/DrawSizePreservingFillContainer.hh"
#include "TestAccess.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <glm/vec2.hpp>
#include <stdexcept>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kEps = 1e-4;

void RequireVec(glm::vec2 v, float x, float y) {
    REQUIRE_THAT(v.x, WithinAbs(x, kEps));
    REQUIRE_THAT(v.y, WithinAbs(y, kEps));
}

struct Scene {
    Container Root;
    DrawSizePreservingFillContainer* Dsp = nullptr;

    Scene(glm::vec2 rootSize, glm::vec2 target, DrawSizePreservationStrategy strategy) {
        Root.Size = rootSize;
        Dsp = &Root.Add<DrawSizePreservingFillContainer>();
        Dsp->TargetDrawSize = target;
        Dsp->Strategy = strategy;
    }

    void Update() { TestAccess::UpdateTree(Root); }
};

} // namespace

TEST_CASE("Minimum scales by the smaller ratio", "[DrawSizePreserving]") {
    Scene s{{2000, 500}, {1000, 500}, DrawSizePreservationStrategy::Minimum};
    s.Update();

    // ratios are (2, 1)
    RequireVec(s.Dsp->Scale, 1, 1);
    RequireVec(s.Dsp->GetDrawSize(), 2000, 500);
}

TEST_CASE("Maximum scales by the larger ratio", "[DrawSizePreserving]") {
    Scene s{{2000, 500}, {1000, 500}, DrawSizePreservationStrategy::Maximum};
    s.Update();

    RequireVec(s.Dsp->Scale, 2, 2);
    RequireVec(s.Dsp->GetDrawSize(), 1000, 250);
}

TEST_CASE("Average scales by the mean ratio", "[DrawSizePreserving]") {
    Scene s{{2000, 500}, {1000, 500}, DrawSizePreservationStrategy::Average};
    s.Update();

    RequireVec(s.Dsp->Scale, 1.5F, 1.5F);
}

TEST_CASE("Separate scales each axis on its own and matches the target exactly",
          "[DrawSizePreserving]") {
    Scene s{{2000, 500}, {1000, 500}, DrawSizePreservationStrategy::Separate};
    s.Update();

    RequireVec(s.Dsp->Scale, 2, 1);
    RequireVec(s.Dsp->GetDrawSize(), 1000, 500);
}

TEST_CASE("Children live in the scaled space", "[DrawSizePreserving]") {
    Scene s{{2000, 1000}, {1000, 500}, DrawSizePreservationStrategy::Minimum};

    auto& child = s.Dsp->Add<Drawable>();
    child.Position = {100, 100};
    child.Size = {10, 10};

    s.Update();

    // Scale is 2, so the child covers (200, 200) to (220, 220) on screen
    const auto quad = ComputeScreenSpaceDrawQuad(child.GetWorldMatrix(), child.GetDrawSize());
    RequireVec(quad[0], 200, 200);
    RequireVec(quad[2], 220, 220);
}

TEST_CASE("The scaled container always covers its parent", "[DrawSizePreserving]") {
    for (const auto strategy :
         {DrawSizePreservationStrategy::Minimum, DrawSizePreservationStrategy::Maximum,
          DrawSizePreservationStrategy::Average, DrawSizePreservationStrategy::Separate}) {
        Scene s{{800, 600}, {1280, 720}, strategy};
        s.Update();

        const auto quad = ComputeScreenSpaceDrawQuad(s.Dsp->GetWorldMatrix(), s.Dsp->GetDrawSize());
        RequireVec(quad[0], 0, 0);
        RequireVec(quad[2], 800, 600);
    }
}

TEST_CASE("It follows the parent when the parent's size changes", "[DrawSizePreserving]") {
    Scene s{{2000, 1000}, {1000, 500}, DrawSizePreservationStrategy::Minimum};
    s.Update();
    RequireVec(s.Dsp->Scale, 2, 2);

    s.Root.Size = {500, 250};
    s.Update();
    RequireVec(s.Dsp->Scale, 0.5F, 0.5F);
}

TEST_CASE("A zero-size parent leaves the scale alone", "[DrawSizePreserving]") {
    Scene s{{0, 0}, {1000, 500}, DrawSizePreservationStrategy::Minimum};
    s.Update();

    RequireVec(s.Dsp->Scale, 1, 1);
}

TEST_CASE("A container without a parent does nothing", "[DrawSizePreserving]") {
    DrawSizePreservingFillContainer c;
    c.Size = {100, 100};

    REQUIRE_NOTHROW(TestAccess::UpdateTree(c));
    RequireVec(c.Scale, 1, 1);
}

TEST_CASE("A zero target size is an error", "[DrawSizePreserving]") {
    Scene s{{800, 600}, {0, 500}, DrawSizePreservationStrategy::Minimum};

    REQUIRE_THROWS_AS(s.Update(), std::runtime_error);
}
