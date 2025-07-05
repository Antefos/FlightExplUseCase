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
        std::queue<T> q;
        std::mutex m;

    public:
        void push(const T &val)
        {
            std::lock_guard<std::mutex> lk(m);
            q.push(val);
        }
        std::vector<T> pop_all()
        {
            std::lock_guard<std::mutex> lk(m);
            std::vector<T> out;
            while (!q.empty())
            {
                out.push_back(q.front());
                q.pop();
            }
            return out;
        }
        std::optional<T> last()
        {
            std::lock_guard<std::mutex> lk(m);
            if (q.empty())
                return std::nullopt;
            return q.back();
        }
    };
} // namespace scheduler