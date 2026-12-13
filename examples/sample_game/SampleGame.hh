#pragma once

#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include <chrono>
#include <panlid2/graphics/Box.hh>

using namespace panlid2;

class SampleGame : public Container {
  protected:
    void Load(const DependencyContainer& deps) override {
        b_ = Add<Box>([](Box& b) {
            b.Position = {100, 100};
            b.Size = {50, 50};
            b.Origin = Anchor::Center;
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
    }

    void Update() override {
        const float angle = std::chrono::duration<float>(GetClock()->GetDeltaTime()).count() * 5;
        b_->Rotation += Angle(angle);
    }

  private:
    Box* b_{};
};
