#pragma once
#include <queue>
#include <mutex>
#include <optional>
#include <vector>

// Thread-safe queue
namespace scheduler
{
    template <typename T>
    class Scheduler
    {
        std::queue<T> m_schedQueue;
        std::mutex m_schedMutex;

    public:
        void push(const T &val)
        {
            std::lock_guard<std::mutex> lk(m_schedMutex);
            m_schedQueue.push(val);
        }
        std::vector<T> pop_all()
        {
            std::lock_guard<std::mutex> lk(m_schedMutex);
            std::vector<T> outData;
            while (!m_schedQueue.empty())
            {
                outData.push_back(m_schedQueue.front());
                m_schedQueue.pop();
            }
            return outData;
        }
    };
} // namespace scheduler