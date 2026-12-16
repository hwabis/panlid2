#pragma once

#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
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

            // todo make the size automatically what the texture is
            // might need autosizeaxes stuff
            s.Size = {200, 50};
            s.Tex = textures.Get("assets/textures/test.png");
        });
    }

    void Update() override {
        const float angle = std::chrono::duration<float>(GetClock()->GetDeltaTime()).count() * 5;
        b_->Rotation += Angle(angle);
    }

  private:
    Box* b_ = nullptr;
};
