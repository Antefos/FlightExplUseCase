#include "sensors/GNSSSensor.hpp"
#include <chrono>
#include <thread>

namespace sensors
{
    GNSSSensor::GNSSSensor(int id, FaultFn fn, sensorDataBuffer::SensorDataBuffer<data::GNSSData> &queueGNSS)
        : BaseSensor(id, fn), m_dataBuffer(queueGNSS) { _sensorPeriod = std::chrono::milliseconds(50); }

    void GNSSSensor::run()
    {
        using namespace std::chrono;
        const auto start = steady_clock::now();
        auto next = start + _sensorPeriod;
        while (running_.load())
        {   
            next += _sensorPeriod;
            double t = duration_cast<duration<double>>(steady_clock::now() - start).count();
            if (_fault(t))
            {
                data::GNSSData data{steady_clock::now(), {3.0 + data::noise_gen(data::rng), 5.0 + data::noise_gen(data::rng), 10.0 + data::noise_gen(data::rng)}, _id};
                TRC_DBG("GNSSSensor: Generated data at " + data.toString());
                // _queueGNSS.push(data);
                m_dataBuffer.push(data);
            }
            else
            {
                TRC_WARN("GNSSSensor:" << _id << " - Fault detected " + std::to_string(t));
            }
            std::this_thread::sleep_until(next);
        }
    }
} // namespace sensors