#include "sensors/IMUSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "taskqueue/TaskQueue.hpp"

static constexpr auto IMU_SENSOR_PERIOD = std::chrono::milliseconds(15);  // 100Hz
namespace sensors
{
IMUSensor::IMUSensor(int id, FaultFn fn, taskqueue::TaskQueue<data::IMUData>& queueIMU)
    : BaseComponent(IMU_SENSOR_PERIOD), BaseSensor(id, fn), m_queueIMU(queueIMU) {
}

void IMUSensor::run() {
    using namespace std::chrono;
    auto start = steady_clock::now();
    auto next = start;
    while (m_running) {
        next += m_period;
        double t = duration_cast<duration<double>>(steady_clock::now() - start).count();
        if (m_fault(t)) {
            static double z{ 0.0 };
            data::IMUData data{ steady_clock::now(),
                                { 0.0 + data::noise_gen(data::rng), 0.0 + data::noise_gen(data::rng), (z += 0.002) + data::noise_gen(data::rng) },
                                m_id };
            TRC_DBG("IMUSensor: Generated data at " + data.toString());
            m_queueIMU.push(std::move(data));
        }
        else {
            TRC_WARN("IMUSensor:" << m_id << " - Fault detected " + std::to_string(t));
        }
        std::this_thread::sleep_until(next);
    }
}
}  // namespace sensors