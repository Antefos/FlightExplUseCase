#include "Scheduler/Task.hpp"

namespace Scheduler
{
    bool Task::operator<(const Task &other) const
    {
        // Higher priority runs first; earlier time runs first if priority is equal
        if (priority != other.priority)
            return priority < other.priority;
        return runAt > other.runAt; // earlier time runs first
    }
} // namespace Scheduler