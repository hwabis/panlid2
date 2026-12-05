#pragma once

#include "panlid2/Angle.hh"
#include "panlid2/Container.hh"
#include "panlid2/Drawable.hh"
#include <panlid2/Box.hh>

using namespace panlid2;

class SampleGame : public Container {
  protected:
    void Load() override {
        Add<Box>([](Box& b) {
            b.Position = {100, 100};
            b.Size = {50, 50};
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
};
