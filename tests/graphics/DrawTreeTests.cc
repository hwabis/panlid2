#include "TestAccess.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/GraphicsUtils.hh"
#include "panlid2/graphics/SizingMode.hh"
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <glm/mat3x3.hpp>
#include <glm/vec2.hpp>
#include <vector>

using namespace panlid2;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kEps = 1e-3;

class DrawnDrawable : public Drawable {
  protected:
    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override {
        total.push_back({
            .Quad = ComputeScreenSpaceDrawQuad(world, drawSize),
            .Color = Color,
        });
    }
};

class DrawnContainer : public Container {
  protected:
    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override {
        total.push_back({
            .Quad = ComputeScreenSpaceDrawQuad(world, drawSize),
            .Color = Color,
        });
    }
};

std::array<glm::vec2, 4> RecursiveQuad(const Drawable& d) {
    return ComputeScreenSpaceDrawQuad(d.GetWorldMatrix(), d.GetDrawSize());
}

void RequireSameQuad(const DrawInfo& info, const std::array<glm::vec2, 4>& expected) {
    for (size_t i = 0; i < 4; ++i) {
        REQUIRE_THAT(info.Quad[i].x, WithinAbs(expected[i].x, kEps));
        REQUIRE_THAT(info.Quad[i].y, WithinAbs(expected[i].y, kEps));
    }
}

class TripleDrawable : public Drawable {
  protected:
    void AddDrawInfo(std::vector<DrawInfo>& total, const glm::mat3& world,
                     glm::vec2 drawSize) const override {
        for (int i = 0; i < 3; ++i) {
            total.push_back({
                .Quad = ComputeScreenSpaceDrawQuad(world, drawSize),
                .Color = {static_cast<float>(i), 0.0F, 0.0F, 1.0F},
            });
        }
    }
};

} // namespace

TEST_CASE("The top-down draw pass gives the same quads as each node's own world matrix",
          "[DrawTree][Transform]") {
    DrawnContainer root;
    root.Position = {5, 7};
    root.Size = {400, 300};

    auto& a = root.Add<DrawnContainer>();
    a.Anchor = Anchor::Center;
    a.Origin = Anchor::Center;
    a.Size = {200, 100};
    a.Rotation = Angle::FromDegrees(30);
    a.Scale = {1.5F, 1.0F};

    auto& b = a.Add<DrawnDrawable>();
    b.XSizing = SizingMode::Relative;
    b.YSizing = SizingMode::Relative;
    b.Size = {0.5F, 0.5F};
    b.Anchor = Anchor::BottomRight;
    b.Origin = Anchor::BottomRight;
    b.Position = {-3, 4};

    auto& c = a.Add<DrawnContainer>();
    c.XSizing = SizingMode::Auto;
    c.YSizing = SizingMode::Auto;
    c.Position = {10, 10};
    c.Shear = {0.2F, 0.0F};

    auto& d = c.Add<DrawnDrawable>();
    d.Size = {30, 20};
    d.Position = {5, 5};
    d.Origin = Anchor::Center;
    d.Rotation = Angle::FromDegrees(10);

    auto& e = root.Add<DrawnDrawable>();
    e.Size = {50, 50};
    e.Anchor = Anchor::TopRight;
    e.Origin = Anchor::TopRight;
    e.Scale = {0.5F, 2.0F};

    std::vector<DrawInfo> info;
    TestAccess::DrawTree(root, info);

    REQUIRE(info.size() == 6);
    RequireSameQuad(info[0], RecursiveQuad(root));
    RequireSameQuad(info[1], RecursiveQuad(a));
    RequireSameQuad(info[2], RecursiveQuad(b));
    RequireSameQuad(info[3], RecursiveQuad(c));
    RequireSameQuad(info[4], RecursiveQuad(d));
    RequireSameQuad(info[5], RecursiveQuad(e));
}

TEST_CASE(
    "A drawable can append several DrawInfos, in order, between its parent and later siblings",
    "[DrawTree]") {
    DrawnContainer root;
    root.Size = {100, 100};
    root.Add<TripleDrawable>().Size = {10, 10};
    root.Add<DrawnDrawable>().Size = {10, 10};

    std::vector<DrawInfo> info;
    TestAccess::DrawTree(root, info);

    REQUIRE(info.size() == 5);
    CHECK(info[1].Color.x == 0.0F);
    CHECK(info[2].Color.x == 1.0F);
    CHECK(info[3].Color.x == 2.0F);
}
