#pragma once
#include <atomic>
#include <thread>
#include <chrono>

class BaseComponent
{
   protected:
    std::chrono::milliseconds m_period;
    std::atomic<bool> m_running{ false };
    std::thread m_thread;
    BaseComponent(std::chrono::milliseconds period) : m_period(period) {
    }

   public:
    virtual ~BaseComponent() {
        stop();
    }
    BaseComponent(const BaseComponent&) = delete;
    BaseComponent& operator=(const BaseComponent&) = delete;
    BaseComponent(BaseComponent&& other) {
        m_period = other.m_period;
        m_running = other.m_running.load();
        m_thread = std::move(other.m_thread);
        other.m_running = false;  // Ensure the moved-from object is not running
    }
    BaseComponent& operator=(BaseComponent&& other) {
        if (this != &other) {
            stop();  // Stop current thread if running
            m_period = other.m_period;
            m_running = other.m_running.load();
            m_thread = std::move(other.m_thread);
            other.m_running = false;  // Ensure the moved-from object is not running
        }
        return *this;
    }

    virtual void run() = 0;

    void start() {
        m_running = true;
        m_thread = std::thread(&BaseComponent::run, this);
    }

    void stop() {
        m_running = false;
        if (m_thread.joinable()) m_thread.join();
    }
};