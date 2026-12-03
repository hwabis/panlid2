#pragma once

#include "panlid2/DrawInfo.hh"
#include "panlid2/Drawable.hh"
#include <memory>
#include <optional>
#include <panlid2/Box.hh>
#include <utility>

using namespace panlid2;

class WeirdBox : public Drawable {
  protected:
    std::optional<DrawInfo> CreateDrawInfo() override {
        return DrawInfo{
            .TopLeft = {120, 120},
            .Size = {200, 100},
        };
    }
};

class SampleGame : public Drawable {
  protected:
    void Load() override {
        auto box1 = std::make_unique<Box>();
        box1->Add<WeirdBox>();
        Add(std::move(box1));
    }

    void Update() override {
        // todo this is frame dependent
        // box_->SetRotation(box_->GetRotation() + 0.1F);
    }
};
