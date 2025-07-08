#pragma once
#include <atomic>
#include <functional>
#include <thread>
#include <chrono>

using FaultFn = std::function<bool(double)>;

template <typename DataType>
class BaseSensor
{
public:
    BaseSensor(int id, FaultFn fn)
        : _id(id), _fault(fn), running_(false) {}

    virtual ~BaseSensor() { stop(); }

    // Delete copy constructor and assignment
    BaseSensor(const BaseSensor &) = delete;
    BaseSensor &operator=(const BaseSensor &) = delete;

    // Define move constructor and assignment
    BaseSensor(BaseSensor &&other) noexcept
        : _id(other._id), _fault(std::move(other._fault)), running_(other.running_.load()), _thread(std::move(other._thread)) {}

    BaseSensor &operator=(BaseSensor &&other) noexcept
    {
        if (this != &other)
        {
            stop();
            _id = other._id;
            _fault = std::move(other._fault);
            running_ = other.running_.load();
            _thread = std::move(other._thread);
        }
        return *this;
    }

    void start()
    {
        running_ = true;
        _thread = std::thread(&BaseSensor::run, this);
    }

    void stop()
    {
        running_ = false;
        if (_thread.joinable())
            _thread.join();
    }

private:
    virtual void run() = 0;
    BaseSensor() = delete; // Default constructor is deleted to prevent instantiation without parameters
protected:
    int _id;
    FaultFn _fault;
    std::atomic<bool> running_;
    std::thread _thread;
    std::chrono::milliseconds _sensorPeriod = std::chrono::milliseconds(0);
};