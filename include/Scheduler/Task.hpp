#pragma once
#include <string>
#include <chrono>
#include <functional>

namespace Scheduler
{
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    class Task
    {
    public:
        int priority;
        std::string name;
        TimePoint runAt;
        std::function<void()> execute;
        std::chrono::milliseconds repeatInterval{0}; // 0 means no repeat
        int stopAfter{0};                            // 0 means only one run
        int runCount{0};                             // tracks how many times the task has run

        Task(int priority,
             const std::string &name,
             TimePoint runAt,
             std::function<void()> execute,
             std::chrono::milliseconds repeatInterval = std::chrono::milliseconds{0},
             int stopAfter = 0)
            : priority(priority),
              name(name),
              runAt(runAt),
              execute(std::move(execute)),
              repeatInterval(repeatInterval),
              stopAfter(stopAfter),
              runCount(0)
        {
        }

        // Higher priority runs first; earlier time runs first if priority is equal
        bool operator<(const Task &other) const;
    };
} // namespace Scheduler