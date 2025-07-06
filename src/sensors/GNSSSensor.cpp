#include "sensors/GNSSSensor.hpp"
#include <chrono>
#include <thread>

namespace sensors
{
    GNSSSensor::GNSSSensor(int id, FaultFn fn, scheduler::Scheduler<data::GNSSData> &output)
        : BaseSensor(id, fn), _output(output) {}

    void GNSSSensor::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto period = 50ms; // 20Hz
        auto next = start;
        while (running_.load())
        {
            next += period;
            double t = duration_cast<duration<double>>(steady_clock::now() - start).count();
            if (_fault(t))
            {
                data::GNSSData data{steady_clock::now(), {3.0 + data::noise_gen(data::rng), 5.0 + data::noise_gen(data::rng), 10.0 + data::noise_gen(data::rng)}, _id};
                TRC_DBG("GNSSSensor: Generated data at " + data.toString());
                _output.push(data);
            }
            else
            {
                TRC_WARN("GNSSSensor:" << _id << " - Fault detected " + std::to_string(t));
            }
            std::this_thread::sleep_until(next);
        }
    }
} // namespace sensors