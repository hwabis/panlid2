#pragma once

#include <panlid2/Box.hh>
#include <panlid2/Game.hh>

using namespace panlid2;

class SampleGameGame : public Game {
  protected:
    void OnLoad() override { box_ = Add<Box>(); }

    void OnUpdate() override {
        // todo this is frame dependent
        // box_->SetRotation(box_->GetRotation() + 0.1F);
    }

  private:
    Box* box_{};
};
