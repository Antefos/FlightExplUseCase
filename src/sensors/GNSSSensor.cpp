#include "sensors/GNSSSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "taskqueue/TaskQueue.hpp"

static constexpr auto GNSS_SENSOR_PERIOD = std::chrono::milliseconds(50);  // 20Hz
namespace sensors
{
GNSSSensor::GNSSSensor(int id, FaultFn fn, taskqueue::TaskQueue<data::GNSSData>& queueGNSS)
    : BaseComponent(GNSS_SENSOR_PERIOD), BaseSensor(id, fn), m_queueGNSS(queueGNSS) {
}

void GNSSSensor::run() {
    using namespace std::chrono;
    const auto start = steady_clock::now();
    auto next = start + m_period;
    while (m_running.load()) {
        next += m_period;
        double t = duration_cast<duration<double>>(steady_clock::now() - start).count();
        if (m_fault(t)) {
            static double z{ 0.0 };
            data::GNSSData data{ steady_clock::now(),
                                 { 3.0 + data::noise_gen(data::rng), 5.0 + data::noise_gen(data::rng), (z += 0.5) + data::noise_gen(data::rng) },
                                 m_id };
            TRC_DBG("GNSSSensor: Generated data at " + data.toString());
            m_queueGNSS.push(std::move(data));
        }
        else {
            TRC_WARN("GNSSSensor:" << m_id << " - Fault detected " + std::to_string(t));
        }
        std::this_thread::sleep_until(next);
    }
}
}  // namespace sensors