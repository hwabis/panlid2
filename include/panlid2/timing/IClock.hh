#pragma once

#include <chrono>
#include <ratio>

namespace panlid2 {

class IClock {
  public:
    virtual ~IClock() = default;
    [[nodiscard]] virtual std::chrono::duration<double, std::milli> GetTime() const = 0;
    [[nodiscard]] virtual double GetRate() const = 0;
    [[nodiscard]] virtual bool IsRunning() const = 0;
};

} // namespace panlid2
