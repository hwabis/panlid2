#pragma once

namespace panlid2 {

class IHostControl {
  public:
    virtual ~IHostControl() = default;

    virtual void RequestQuit() = 0;
    virtual void RequestToggleThreading() = 0;
    virtual void RequestCycleFrameLimit() = 0;
};

} // namespace panlid2
