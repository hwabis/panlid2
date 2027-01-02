#pragma once

#include "PulsingBox.hh"
#include "panlid2/audio/IAudioStore.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/graphics/drawables/ClickableContainer.hh"
#include "panlid2/graphics/drawables/DrawSizePreservingFillContainer.hh"
#include "panlid2/graphics/drawables/Sprite.hh"
#include "panlid2/graphics/drawables/SpriteText.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/textures/ITextureStore.hh"
#include <chrono>
#include <panlid2/graphics/drawables/Box.hh>

using namespace panlid2;
using namespace std::chrono_literals;

class SampleGame : public Container {
  protected:
    void Load(const DependencyContainer& deps) override {

        Add<DrawSizePreservingFillContainer>([this, &deps](DrawSizePreservingFillContainer& d) {
            b_ = &d.Add<Box>([](Box& b) {
                b.Position = {100, 100};
                b.Size = {50, 50};
                b.Origin = Anchor::Center;
                b.Color = {0, 0, 1, 1};
                b.CornerRadius = 10;
            });

            d.Add<Container>([](Container& c) {
                c.Position = {200, 100};
                c.Add<Box>([](Box& b) {
                    b.Size = {100, 100};
                    b.Shear.x = 0.5;
                    b.CornerRadius = 20;
                    b.BorderColor = {1, 0, 0, 1};
                    b.BorderWidth = 3;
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

            d.Add<Sprite>([&](Sprite& s) {
                s.Anchor = Anchor::CenterRight;
                s.Origin = Anchor::CenterRight;
                s.XSizing = SizingMode::Auto;
                s.YSizing = SizingMode::Auto;
                s.Tex = textures.Get("assets/textures/test.png");
            });

            d.Add<Sprite>([&](Sprite& s) {
                s.Anchor = Anchor::BottomRight;
                s.Origin = Anchor::BottomRight;
                s.Size = {50, 50};
                s.CornerRadius = 10;
                s.Tex = textures.Get("assets/textures/test.png");
            });

            d.Add<Container>([](Container& c) {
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

            d.Add<Sprite>([&](Sprite& s) {
                s.Anchor = Anchor::BottomLeft;
                s.Origin = Anchor::BottomLeft;
                s.XSizing = panlid2::SizingMode::Relative;
                s.Size = {0.8, 100};
            });

            auto& audio = deps.Get<IAudioStore>();

            d.Add<ClickableContainer>([&audio](ClickableContainer& button) {
                button.Anchor = Anchor::TopRight;
                button.Origin = Anchor::TopRight;
                button.XSizing = SizingMode::Auto;
                button.YSizing = SizingMode::Auto;
                button.Position = {-20, 20};

                auto* text = &button.Add<SpriteText>("hi BYE 123 !? ...");
                const glm::vec2 home = button.Position;

                button.Action = [&button, &audio, text, home]() {
                    text->SetText(text->GetText() + "e");
                    button.AddTransform(button.Position, home - glm::vec2{20, 20}, 1s, Easing::Out)
                        .Then()
                        .AddTransform(button.Position, home, 0.5s, Easing::Out);
                    auto sample = audio.GetSample("assets/audio/Alarm02.wav");
                    sample.Play();
                };
            });

            d.Add<PulsingBox>([](PulsingBox& d) {
                d.Anchor = Anchor::TopCenter;
                d.Origin = Anchor::TopCenter;
                d.Size = {200.0F, 200.0F};
                d.Color = {0.2F, 0.8F, 1.0F, 1.0F};
            });
        });
    }

    void Update() override {
        const float angle = std::chrono::duration<float>(GetClock()->GetDeltaTime()).count() * 5;
        b_->Rotation += Angle(angle);
    }

  private:
    Box* b_ = nullptr;
};
