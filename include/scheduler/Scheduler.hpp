#pragma once
#include <queue>
#include <mutex>
#include <optional>

// Thread-safe queue
namespace scheduler
{
    template <typename T>
    class Scheduler
    {
        std::queue<T> schedQueue;
        std::mutex schedMutex;

    public:
        void push(const T &val)
        {
            std::lock_guard<std::mutex> lk(schedMutex);
            schedQueue.push(val);
        }
        std::vector<T> pop_all()
        {
            std::lock_guard<std::mutex> lk(schedMutex);
            std::vector<T> outData;
            while (!schedQueue.empty())
            {
                outData.push_back(schedQueue.front());
                schedQueue.pop();
            }
            return outData;
        }
    };
} // namespace scheduler