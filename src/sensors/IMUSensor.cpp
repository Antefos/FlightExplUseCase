#include "sensors/IMUSensor.hpp"
#include <chrono>
#include <thread>

namespace sensors
{
    IMUSensor::IMUSensor(int id, FaultFn fn, scheduler::Scheduler<data::IMUData> &output)
        : BaseSensor(id, fn), _output(output) {}

    void IMUSensor::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto period = 10ms; // 100Hz
        auto next = start;
        while (running_)
        {
            next += period;
            double t = duration_cast<duration<double>>(steady_clock::now() - start).count();
            if (_fault(t))
            {
                data::IMUData data{steady_clock::now(), {1.0 + data::noise_gen(data::rng), 0.5 + data::noise_gen(data::rng), 0.0 + data::noise_gen(data::rng)}, _id};
                TRC_DEBUG("IMUSensor: Generated data at " + data.toString());
                _output.push(data);
            }
            else
            {
                TRC_WARN("IMUSensor:" << _id <<" - Fault detected " + std::to_string(t));
            }
            std::this_thread::sleep_until(next);
        }
    }
} // namespace sensors