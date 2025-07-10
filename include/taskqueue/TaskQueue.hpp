#pragma once
#include <queue>
#include <mutex>
#include <optional>
#include <vector>

// Thread-safe queue
namespace taskqueue
{
template <typename T>
class TaskQueue
{
    std::queue<T> m_schedQueue;
    std::mutex m_schedMutex;

   public:
    // Copy version
    void push(const T& val) {
        std::lock_guard<std::mutex> lk(m_schedMutex);
        m_schedQueue.push(val);
    }

    // Move version
    void push(T&& val) {
        std::lock_guard<std::mutex> lk(m_schedMutex);
        m_schedQueue.push(std::move(val));
    }

    std::vector<T> pop_all() {
        std::lock_guard<std::mutex> lk(m_schedMutex);
        std::vector<T> outData;
        outData.reserve(m_schedQueue.size());

        while (!m_schedQueue.empty()) {
            outData.push_back(std::move(m_schedQueue.front()));
            m_schedQueue.pop();
        }
        return outData;
    }

    std::optional<T> peek_last() const {
        std::lock_guard<std::mutex> lk(m_schedMutex);
        if (m_schedQueue.empty()) {
            return std::nullopt;
        }

        return m_schedQueue.back();
    }
};
}  // namespace taskqueue