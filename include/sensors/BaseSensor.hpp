#pragma once
#include <atomic>
#include <functional>
#include <thread>
#include <chrono>

using FaultFn = std::function<bool(double)>;

template <typename DataType>
class BaseSensor
{
   protected:
    int m_id;
    FaultFn m_fault;
    std::atomic<bool> m_running;
    std::thread m_thread;
    std::chrono::milliseconds m_sensorPeriod = std::chrono::milliseconds(0);

   public:
    BaseSensor(int id, FaultFn fn) : m_id(id), m_fault(fn), m_running(false) {
    }

    virtual ~BaseSensor() {
        stop();
    }

    // Delete copy constructor and assignment
    BaseSensor(const BaseSensor&) = delete;
    BaseSensor& operator=(const BaseSensor&) = delete;

    // Define move constructor and assignment
    BaseSensor(BaseSensor&& other) noexcept
        : m_id(other.m_id),
          m_fault(std::move(other.m_fault)),
          m_running(other.m_running.load()),
          m_thread(std::move(other.m_thread)),
          m_sensorPeriod(other.m_sensorPeriod) {
    }

    BaseSensor& operator=(BaseSensor&& other) noexcept {
        if (this != &other) {
            stop();
            m_id = other.m_id;
            m_fault = std::move(other.m_fault);
            m_running = other.m_running.load();
            m_thread = std::move(other.m_thread);
            m_sensorPeriod = other.m_sensorPeriod;
        }
        return *this;
    }

    virtual void run() = 0;

    virtual void start() {
        m_running = true;
        m_thread = std::thread(&BaseSensor::run, this);
    }

    virtual void stop() {
        m_running = false;
        if (m_thread.joinable()) m_thread.join();
    }
};