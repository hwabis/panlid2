#include "panlid2/threading/Scheduler.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include "panlid2/timing/IClock.hh"
#include <algorithm>
#include <functional>
#include <mutex>
#include <utility>

namespace panlid2 {

ScheduledTaskKey Scheduler::Add(std::function<void()> fn) {
    return AddDelayed(std::move(fn), Duration{0.0});
}

ScheduledTaskKey Scheduler::AddDelayed(std::function<void()> fn, Duration delay) {
    std::scoped_lock lock(mutex_);

    const ScheduledTaskKey key = nextKey_;
    nextKey_ = ScheduledTaskKey{nextKey_.GetValue() + 1};

    pending_.push_back(ScheduledTask{
        .Key = key,
        .Fn = std::move(fn),
        .Delay = std::max(delay, Duration{0.0}),
    });

    return key;
}

ScheduledTaskKey Scheduler::AddRepeated(std::function<void()> fn, Duration interval,
                                        Duration initialDelay) {
    std::scoped_lock lock(mutex_);

    const ScheduledTaskKey key = nextKey_;
    nextKey_ = ScheduledTaskKey{nextKey_.GetValue() + 1};

    pending_.push_back(ScheduledTask{
        .Key = key,
        .Fn = std::move(fn),
        .Delay = std::max(initialDelay, Duration{0.0}),
        .RepeatInterval = std::max(interval, Duration{0.0}),
    });

    return key;
}

bool Scheduler::Cancel(ScheduledTaskKey key) {
    if (!key) {
        return false;
    }

    std::scoped_lock lock(mutex_);

    if (const auto it = std::ranges::find(pending_, key, &ScheduledTask::Key);
        it != pending_.end()) {
        pending_.erase(it);
        return true;
    }

    if (const auto it = std::ranges::find(tasks_, key, &ScheduledTask::Key); it != tasks_.end()) {
        tasks_.erase(it);
        std::ranges::make_heap(tasks_, kEarlierFirst);
        return true;
    }

    if (runningTaskKey_ == key && !runningTaskCancelled_) {
        runningTaskCancelled_ = true;
        return true;
    }

    return false;
}

void Scheduler::CancelAll() {
    std::scoped_lock lock(mutex_);
    pending_.clear();
    tasks_.clear();
    runningTaskCancelled_ = true;
}

bool Scheduler::HasPendingTasks() const {
    std::scoped_lock lock(mutex_);
    return !pending_.empty() || !tasks_.empty();
}

void Scheduler::Update(const IClock& clock) {
    EnsureUpdateThread();

    const Duration now = clock.GetTime();
    {
        std::scoped_lock lock(mutex_);

        for (auto& task : pending_) {
            task.ExecutionTime = now + task.Delay;
            tasks_.push_back(std::move(task));
            std::ranges::push_heap(tasks_, kEarlierFirst);
        }

        pending_.clear();
    }

    while (true) {
        ScheduledTask nextTask;

        {
            std::scoped_lock lock(mutex_);
            if (tasks_.empty() || tasks_.front().ExecutionTime > now) {
                break;
            }

            std::ranges::pop_heap(tasks_, kEarlierFirst);
            nextTask = std::move(tasks_.back());
            tasks_.pop_back();

            runningTaskKey_ = nextTask.Key;
            runningTaskCancelled_ = false;
        }

        if (nextTask.Fn) {
            try {
                nextTask.Fn();
            } catch (...) {
                std::scoped_lock lock(mutex_);
                runningTaskKey_ = ScheduledTaskKey{};
                runningTaskCancelled_ = false;
                throw;
            }
        }

        {
            std::scoped_lock lock(mutex_);

            const bool wasCancelled = runningTaskCancelled_;
            runningTaskKey_ = ScheduledTaskKey{};
            runningTaskCancelled_ = false;

            if (nextTask.RepeatInterval.has_value() && !wasCancelled) {
                nextTask.Delay = *nextTask.RepeatInterval;

                if (nextTask.Delay <= Duration{0.0}) {
                    pending_.push_back(std::move(nextTask));
                } else {
                    nextTask.ExecutionTime += *nextTask.RepeatInterval;

                    // Don't make repeated task fire immediately
                    if (nextTask.ExecutionTime <= now) {
                        nextTask.ExecutionTime = now + *nextTask.RepeatInterval;
                    }

                    tasks_.push_back(std::move(nextTask));
                    std::ranges::push_heap(tasks_, kEarlierFirst);
                }
            }
        }
    }
}

} // namespace panlid2
