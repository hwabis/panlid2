#pragma once

#include "panlid2/Container.hh"
#include "panlid2/Drawable.hh"
#include <memory>
#include <panlid2/Box.hh>
#include <utility>

using namespace panlid2;

class SampleGame : public Container {
  protected:
    void Load() override {
        auto container1 = std::make_unique<Container>();

        // todo make an "options" ctor so we can add and specify box all in one statement
        auto* box1 = container1->Add<Box>();
        box1->Position = {100.0F, 100.0F};
        box1->Size = {50.0F, 50.0F};

        auto box2 = std::make_unique<Box>();
        box2->Position = {120.0F, 120.0F};
        box2->Size = {60.0F, 60.0F};
        container1->Add(std::move(box2));

        auto* container2 = container1->Add<Container>();
        container2->Position = {250.0F, 250.0F};

        auto* box3 = container2->Add<Box>();
        box3->Size = {100.0F, 100.0F};

        Add(std::move(container1));
    }

    void Update() override {
        // todo this is frame dependent
        // box_->SetRotation(box_->GetRotation() + 0.1F);
    }
};
