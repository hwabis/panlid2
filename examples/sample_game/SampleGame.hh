#pragma once

#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/graphics/Sprite.hh"
#include "panlid2/textures/ITextureStore.hh"
#include <chrono>
#include <panlid2/graphics/Box.hh>

using namespace panlid2;

class SampleGame : public Container {
  protected:
    void Load(const DependencyContainer& deps) override {
        b_ = &Add<Box>([](Box& b) {
            b.Position = {100, 100};
            b.Size = {50, 50};
            b.Origin = Anchor::Center;
            b.Color = {0, 0, 1, 1};
        });

        Add<Container>([](Container& c) {
            c.Position = {200, 100};
            c.Add<Box>([](Box& b) {
                b.Size = {100, 100};
                b.Shear.x = 0.5;
            });
            c.Add<Container>([](Container& c) {
                c.Position = glm::vec2{0, 120};
                c.Add<Box>([](Box& b) {
                    b.Size = {50, 50};
                    b.Rotation = Angle::FromDegrees(15);
                });
            });
        });

        auto& textures = deps.Get<ITextureStore>();

        Add<Sprite>([&](Sprite& s) {
            s.Anchor = Anchor::CenterRight;
            s.Origin = Anchor::CenterRight;
            s.XSizing = SizingMode::Auto;
            s.YSizing = SizingMode::Auto;
            s.Tex = textures.Get("assets/textures/test.png");
        });

        Add<Container>([](Container& c) {
            c.Anchor = Anchor::Center;
            c.Origin = Anchor::Center;
            c.XSizing = SizingMode::Auto;
            c.YSizing = SizingMode::Auto;

            c.Add<Sprite>([](Sprite& s) {
                s.XSizing = panlid2::SizingMode::Relative;
                s.YSizing = panlid2::SizingMode::Relative;
                s.Size = {1, 1};
                s.Color = {.2, .2, .2, 1};
            });
            c.Add<Sprite>([](Sprite& s) {
                s.Size = {100, 40};
                s.Color = {1, 0, 0, 1};
                s.Scale = {2, 1};
            });
            c.Add<Sprite>([](Sprite& s) {
                s.Origin = Anchor::Center;
                s.Position = {80, 30};
                s.Size = {60, 60};
                s.Color = {0, 1, 0, 1};
            });
        });

        Add<Sprite>([&](Sprite& s) {
            s.Anchor = Anchor::BottomLeft;
            s.Origin = Anchor::BottomLeft;
            s.XSizing = panlid2::SizingMode::Relative;
            s.Size = {0.8, 100};
        });
    }

    void Update() override {
        const float angle = std::chrono::duration<float>(GetClock()->GetDeltaTime()).count() * 5;
        b_->Rotation += Angle(angle);
    }

  private:
    Box* b_ = nullptr;
};

class Stress : public Container {
  public:
    Stress(int perLevel, int depth) {
        for (int i = 0; i < perLevel; ++i) {
            auto& s = Add<Sprite>();
            s.Size = {4, 4};
            s.Position = {static_cast<float>(i % 100) * 5, static_cast<float>(i / 100) * 5};
            s.Color = {1, 1, 1, 0.5F};
        }
        if (depth > 0) {
            Add<Stress>(perLevel, depth - 1);
        }
    }
};
