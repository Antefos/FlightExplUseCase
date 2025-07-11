#pragma once
#include <queue>
#include <shared_mutex>
#include <optional>
#include <vector>

// Thread-safe queue
namespace taskqueue
{
template <typename T>
class TaskQueue
{
    std::queue<T> m_schedQueue;
    std::shared_mutex m_schedMutex;

   public:
    void push(const T& val) {
        std::lock_guard<std::shared_mutex> lk(m_schedMutex);
        m_schedQueue.push(val);
    }

    void push(T&& val) {
        std::lock_guard<std::shared_mutex> lk(m_schedMutex);
        m_schedQueue.push(std::move(val));
    }

    std::vector<T> pop_all() {
        std::lock_guard<std::shared_mutex> lk(m_schedMutex);
        std::vector<T> outData;
        outData.reserve(m_schedQueue.size());

        while (!m_schedQueue.empty()) {
            outData.push_back(std::move(m_schedQueue.front()));
            m_schedQueue.pop();
        }
        return outData;
    }

    std::vector<T> pop_all_but_last() {
        std::lock_guard<std::shared_mutex> lk(m_schedMutex);
        std::vector<T> outData;
        if (m_schedQueue.empty()) {
            return outData;
        }

        outData.reserve(m_schedQueue.size());

        while (m_schedQueue.size() > 1) {
            outData.push_back(std::move(m_schedQueue.front()));
            m_schedQueue.pop();
        }
        outData.push_back(m_schedQueue.back());  // copy last element without popping it
        return outData;
    }

    std::optional<T> peek_last() {
        std::shared_lock lk(m_schedMutex);
        if (m_schedQueue.empty()) {
            return std::nullopt;
        }

        return m_schedQueue.back();
    }
};
}  // namespace taskqueue