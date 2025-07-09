#pragma once
#include <atomic>
#include <functional>
#include <thread>
#include <chrono>

using FaultFn = std::function<bool(double)>;

class BaseSensor
{
   protected:
    uint8_t m_id;
    FaultFn m_fault;
    BaseSensor(int id, FaultFn fn) : m_id(id), m_fault(fn) {
    }
    BaseSensor(const BaseSensor&) = delete;
    BaseSensor& operator=(const BaseSensor&) = delete;
    BaseSensor(BaseSensor&& other) : m_id(other.m_id), m_fault(std::move(other.m_fault)) {
    }
    BaseSensor& operator=(BaseSensor&& other) {
        if (this != &other) {
            m_id = other.m_id;
            m_fault = std::move(other.m_fault);
        }
        return *this;
    }

   public:
    virtual ~BaseSensor() {
    }
};