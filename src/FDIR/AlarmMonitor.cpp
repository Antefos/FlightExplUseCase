#include "FDIR/AlarmMonitor.hpp"
#include "FDIR/FDIR.hpp"
#include "logger/TraceLogger.hpp"
#include "taskqueue/TaskQueue.hpp"  // Include the header defining TaskQueue

namespace fdir
{
static constexpr auto ALARM_CHECK_INTERVAL_MS = std::chrono::milliseconds(20);  // 50Hz

AlarmMonitor::AlarmMonitor(taskqueue::TaskQueue<fdir::Alarm>& alarmQueue) : BaseComponent(ALARM_CHECK_INTERVAL_MS), m_alarmQueue(alarmQueue) {
}

void AlarmMonitor::run() {
    using namespace std::chrono;
    auto next = steady_clock::now();

    while (m_running) {
        next += m_period;

        auto alarms = m_alarmQueue.pop_all();
        for (const auto& alarm : alarms) {
            auto now = steady_clock::now();
            double seconds = duration_cast<duration<double>>(now - m_startTime).count();
            TRC_ERROR("ALARM: [" + std::to_string(seconds) + "s] " + alarm.toString());
        }

        std::this_thread::sleep_until(next);
    }
}
AlarmMonitor::~AlarmMonitor() {
    TRC_INFO("AlarmMonitor stopped.");
}
}  // namespace fdir