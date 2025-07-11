#include "FDIR/FDIR.hpp"
#include <sstream>

namespace fdir
{

std::string Alarm::toString() const {
    std::ostringstream oss;
    oss << FDIR::alarmTypeToString(m_type);
    if (m_sensorId >= 0) {
        oss << " [sensor_" << m_sensorId << "]";
    }
    oss << ": " << m_message;
    return oss.str();
}

std::ostream& operator<<(std::ostream& os, const Alarm& alarm) {
    os << alarm.toString();
    return os;
}

FDIR::FDIR(taskqueue::TaskQueue<processSensor::ProcessedData>& processor_queue,
           std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> imu_queues,
           std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> gnss_queues,
           taskqueue::TaskQueue<Alarm>& alarm_queue)
    : BaseComponent(FDIR_PERIOD),
      m_processorQueue(processor_queue),
      m_imuQueues(std::move(imu_queues)),
      m_gnssQueues(std::move(gnss_queues)),
      m_alarmQueue(alarm_queue),
      m_processorMissCount(0),
      m_lastProcessedDataTimestamp(std::chrono::steady_clock::now()) {
    // Initialize sensor miss counters
    for (int i = 0; i < static_cast<int>(m_imuQueues.size()); ++i) {
        m_imuMissCount[i + 1] = 0;
    }
    for (int i = 0; i < static_cast<int>(m_gnssQueues.size()); ++i) {
        m_gnssMissCount[i + 1] = 0;
    }
}

FDIR::~FDIR() {
    printSystemStatus();
    TRC_INFO("Failed sensors: " + std::to_string(getFailedSensorCount()));
    TRC_INFO("System health: " + std::string(isSystemHealthy() ? "HEALTHY" : "DEGRADED"));
    stop();
}

void FDIR::run() {
    using namespace std::chrono;
    auto next = steady_clock::now();

    while (m_running) {
        next += m_period;

        checkProcessorHealth();
        checkSensorHealth();

        std::this_thread::sleep_until(next);
    }
}

void FDIR::checkProcessorHealth() {
    using namespace std::chrono;
    auto latest_processed = m_processorQueue.peek_last();
    auto now = steady_clock::now();

    if (latest_processed.has_value()) {
        // Update last valid processed data timestamp
        m_lastProcessedDataTimestamp = latest_processed->m_timestamp;
        m_processorMissCount = 0;

        const auto& latest = *latest_processed;

        // Check if processSensor has usable output
        bool hasUsableOutput = latest.m_hasValidImu || (latest.m_hasValidGnss && !latest.m_gnssOutdated);

        if (!hasUsableOutput) {
            raiseAlarm(AlarmType::PROCESSOR_NO_VALID_OUTPUT, "No usable data (IMU invalid, GNSS old/missing)");
        }
    }
    else {
        // No processed data at all yet
        if (now - m_lastProcessedDataTimestamp > PROCESSOR_NOMINAL_PERIOD) {
            raiseAlarm(AlarmType::PROCESSOR_NO_VALID_OUTPUT,
                       "No processSensor output for " + std::to_string(duration_cast<milliseconds>(now - m_lastProcessedDataTimestamp).count()) + "ms");
        }
        // (m_processorMissCount is now legacy, kept for backwards compatibility)
        m_processorMissCount++;
    }
}

void FDIR::checkSensorHealth() {
    checkIMUHealth();
    checkGNSSHealth();
}

void FDIR::checkIMUHealth() {
    using namespace std::chrono;
    auto now = steady_clock::now();
    for (size_t i = 0; i < m_imuQueues.size(); ++i) {
        int sensor_id = static_cast<int>(i + 1);
        auto imu_last = m_imuQueues[i].get().peek_last();

        if (imu_last.has_value()) {
            m_imuLastTimestamp[sensor_id] = imu_last->m_timestamp;
        }

        bool fresh = false;
        if (m_imuLastTimestamp.find(sensor_id) != m_imuLastTimestamp.end()) {
            fresh = (now - m_imuLastTimestamp[sensor_id] <= MAX_SENSOR_MISS * IMU_NOMINAL_PERIOD);
        }
        updateSensorStatus(sensor_id, fresh, m_imuMissCount, AlarmType::SENSOR_FAILURE_IMU);
    }
}

void FDIR::checkGNSSHealth() {
    using namespace std::chrono;
    auto now = steady_clock::now();
    for (size_t i = 0; i < m_gnssQueues.size(); ++i) {
        int sensor_id = static_cast<int>(i + 1);
        auto gnss_last = m_gnssQueues[i].get().peek_last();

        if (gnss_last.has_value()) {
            m_gnssLastTimestamp[sensor_id] = gnss_last->m_timestamp;
        }

        bool fresh = false;
        if (m_gnssLastTimestamp.find(sensor_id) != m_gnssLastTimestamp.end()) {
            fresh = (now - m_gnssLastTimestamp[sensor_id] <= MAX_SENSOR_MISS * GNSS_NOMINAL_PERIOD);
        }
        updateSensorStatus(sensor_id, fresh, m_gnssMissCount, AlarmType::SENSOR_FAILURE_GNSS);
    }
}

void FDIR::updateSensorStatus(int sensor_id, bool has_data, std::unordered_map<int, int>& miss_count_map, AlarmType alarm_type) {
    if (has_data) {
        miss_count_map[sensor_id] = 0;
    }
    else {
        miss_count_map[sensor_id]++;
        if (miss_count_map[sensor_id] >= MAX_SENSOR_MISS) {
            std::string sensor_type = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? "IMU" : "GNSS";
            raiseAlarm(alarm_type, sensor_type + " no data for " + std::to_string(MAX_SENSOR_MISS) + " intervals", sensor_id);
        }
    }
}

void FDIR::raiseAlarm(AlarmType type, const std::string& message, int sensor_id) {
    Alarm alarm;
    alarm.m_timestamp = std::chrono::steady_clock::now();
    alarm.m_type = type;
    alarm.m_message = message;
    alarm.m_sensorId = sensor_id;

    m_alarmQueue.push(std::move(alarm));
}

std::string FDIR::alarmTypeToString(AlarmType type) {
    switch (type) {
        case AlarmType::PROCESSOR_NO_VALID_OUTPUT:
            return "PROCESSOR_NO_VALID_OUTPUT";
        case AlarmType::SENSOR_FAILURE_IMU:
            return "IMU_FAILURE";
        case AlarmType::SENSOR_FAILURE_GNSS:
            return "GNSS_FAILURE";
        default:
            return "UNKNOWN";
    }
}

void FDIR::printSystemStatus() const {
    TRC_INFO("FDIR System Status:");

    for (const auto& [id, missCount] : m_imuMissCount) {
        std::string state = (missCount >= MAX_SENSOR_MISS) ? "FAILED" : "HEALTHY";
        TRC_INFO("FDIR:  IMU[" + std::to_string(id) + "]: " + state + " (misses: " + std::to_string(missCount) + ")");
    }

    for (const auto& [id, missCount] : m_gnssMissCount) {
        std::string state = (missCount >= MAX_SENSOR_MISS) ? "FAILED" : "HEALTHY";
        TRC_INFO("FDIR:  GNSS[" + std::to_string(id) + "]: " + state + " (misses: " + std::to_string(missCount) + ")");
    }
}

int FDIR::getFailedSensorCount() const {
    int count = 0;
    for (const auto& [id, missCount] : m_imuMissCount) {
        if (missCount >= MAX_SENSOR_MISS) count++;
    }
    for (const auto& [id, missCount] : m_gnssMissCount) {
        if (missCount >= MAX_SENSOR_MISS) count++;
    }
    return count;
}

bool FDIR::isSystemHealthy() const {
    return getFailedSensorCount() == 0;
}

}  // namespace fdir