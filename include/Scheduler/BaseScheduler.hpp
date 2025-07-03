#pragma once

#include "Scheduler/Task.hpp"
#include <queue>
#include <mutex>

namespace Scheduler
{
    class BaseScheduler
    {
    private:
        std::priority_queue<Task> tasks;
        std::mutex queueMutex;

    public:
        void addTask(const Task &task);
        void run();
        int getTaskCount() const
        {
            return tasks.size();
        }
    };

} // namespace Scheduler