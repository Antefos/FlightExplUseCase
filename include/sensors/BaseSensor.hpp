#pragma once
#include <atomic>
#include <functional>
#include <thread>

using FaultFn = std::function<bool(double)>;

template <typename DataType>
class BaseSensor {
protected:
    int _id;
    FaultFn _fault;
    std::atomic<bool> running_;
    std::thread _thread;
public:
    BaseSensor(int id, FaultFn fn)
        : _id(id), _fault(fn), running_(false) {}

    virtual ~BaseSensor() { stop(); }

    virtual void run() = 0;

    virtual void start() {
        running_ = true;
        _thread = std::thread(&BaseSensor::run, this);
    }

    virtual void stop() {
        running_ = false;
        if (_thread.joinable()) _thread.join();
    }
};