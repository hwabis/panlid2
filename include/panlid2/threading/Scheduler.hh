#pragma once

#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/timing/IClock.hh"
#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <ratio>
#include <vector>

namespace panlid2 {

// This class is thread-safe (with a caller for Update)
class Scheduler {
  public:
    using Duration = std::chrono::duration<double, std::milli>;

    ScheduledTaskKey Add(std::function<void()> fn);
    ScheduledTaskKey AddDelayed(std::function<void()> fn, Duration delay);
    ScheduledTaskKey AddRepeated(std::function<void()> fn, Duration interval,
                                 Duration initialDelay = Duration{0.0});

    bool Cancel(ScheduledTaskKey key);
    void CancelAll();
    [[nodiscard]] bool HasPendingTasks() const;

  private:
    friend class Drawable;
    friend struct TestAccess;

    void update(const IClock& clock);

    struct ScheduledTask {
        ScheduledTaskKey Key;
        std::function<void()> Fn;
        Duration Delay{0.0};
        Duration ExecutionTime{0.0}; // current time + delay
        std::optional<Duration> RepeatInterval;
    };

    static constexpr auto kEarlierFirst = [](const ScheduledTask& a, const ScheduledTask& b) {
        if (a.ExecutionTime != b.ExecutionTime) {
            return a.ExecutionTime > b.ExecutionTime;
        }
        return a.Key > b.Key;
    };

    mutable std::mutex mutex_;
    std::vector<ScheduledTask> pending_;
    std::vector<ScheduledTask> tasks_;
    ScheduledTaskKey nextKey_{0};
    std::optional<ScheduledTaskKey> runningTaskKey_;
    bool runningTaskCancelled_ = false;
};

} // namespace panlid2
