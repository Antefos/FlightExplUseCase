#include "FDIR/FDIR.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace fdir
{
    std::mutex FDIR::m_FDIRMutex;
    std::string Alarm::toString() const
    {
        std::ostringstream oss;
        oss << "{type=[" << static_cast<int>(m_type) << "] " << FDIR::alarmTypeToString(m_type);
        if (m_sensorId >= 0)
        {
            oss << ", sensor_id=" << m_sensorId;
        }
        oss << ", msg=\"" << m_message << "\"}";
        return oss.str();
    }

    std::ostream &operator<<(std::ostream &os, const Alarm &alarm)
    {
        os << alarm.toString();
        return os;
    }

    FDIR::FDIR(scheduler::Scheduler<processData::ProcessedData> &processor_queue,
               std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
               std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues,
               scheduler::Scheduler<Alarm> &alarm_queue)
        : m_running(false), m_processorQueue(processor_queue),
          m_imuQueues(std::move(imu_queues)), m_gnssQueues(std::move(gnss_queues)),
          m_alarmQueue(alarm_queue)
    {
        auto now = std::chrono::steady_clock::now();
        m_lastProcessorOutput = now;
        m_lastCheckTime = now;

        // Initialize IMU health status
        for (size_t i = 0; i < m_imuQueues.size(); ++i)
        {
            SensorHealthStatus status;
            status.m_sensorId = static_cast<int>(i + 1);
            status.m_lastDataTime = now;
            m_imuHealth[status.m_sensorId] = status;
        }

        // Initialize GNSS health status
        for (size_t i = 0; i < m_gnssQueues.size(); ++i)
        {
            SensorHealthStatus status;
            status.m_sensorId = static_cast<int>(i + 1);
            status.m_lastDataTime = now;
            m_gnssHealth[status.m_sensorId] = status;
        }
    }

    FDIR::~FDIR()
    {
        stop();
    }

    void FDIR::start()
    {
        m_running = true;
        m_fdirThread = std::thread(&FDIR::run, this);
        TRC_INFO("FDIR: Started fault detection and isolation system");
    }

    void FDIR::stop()
    {
        m_running = false;
        if (m_fdirThread.joinable())
        {
            m_fdirThread.join();
        }
        TRC_INFO("FDIR: Stopped");
    }

    void FDIR::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto period = 20ms; // Run FDIR at 50Hz (same as processor)
        auto next = start;

        while (m_running)
        {
            next += period;
            auto current_time = steady_clock::now();

            // Check processor health
            checkProcessorHealth();

            // Check sensor health
            checkSensorHealth();

            m_lastCheckTime = current_time;
            std::this_thread::sleep_until(next);
        }
    }

    void FDIR::checkProcessorHealth()
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();

        // Check if processor has produced output recently
        auto processed_data = m_processorQueue.pop_all();
        if (!processed_data.empty())
        {
            m_lastProcessorOutput = current_time;

            // Check the latest processed data for validity issues
            const auto &latest = processed_data.back();

            if (!latest.m_hasValidImu && !latest.m_missingImuData)
            {
                raiseAlarm(AlarmType::PROCESSOR_INVALID_DATA,
                           "Processor output lacks valid IMU data");
            }

            if (latest.m_gnssOutdated)
            {
                raiseAlarm(AlarmType::GNSS_DATA_OUTDATED,
                           "GNSS data is outdated (>1s old)");
            }

            if (latest.m_missingImuData || latest.m_missingGnssData)
            {
                raiseAlarm(AlarmType::PROCESSOR_INVALID_DATA,
                           "Processor flagged missing sensor data");
            }
        }
        else
        {
            // No processor output received
            auto time_since_last = duration_cast<milliseconds>(current_time - m_lastProcessorOutput);
            if (time_since_last > PROCESSOR_TIMEOUT)
            {
                raiseAlarm(AlarmType::PROCESSOR_NO_OUTPUT,
                           "Processor has not produced output for " +
                               std::to_string(time_since_last.count()) + "ms");
            }
        }
    }

    void FDIR::checkSensorHealth()
    {
        checkIMUHealth();
        checkGNSSHealth();
    }

    void FDIR::checkIMUHealth()
    {
        using namespace std::chrono;

        for (size_t i = 0; i < m_imuQueues.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            auto imu_data = m_imuQueues[i].get().pop_all();
            bool has_data = !imu_data.empty();

            if (has_data)
            {
                // Update last data time to most recent
                auto latest_time = std::max_element(imu_data.begin(), imu_data.end(),
                                                    [](const auto &a, const auto &b)
                                                    { return a.m_timestamp < b.m_timestamp; })
                                       ->m_timestamp;
                m_imuHealth[sensor_id].m_lastDataTime = latest_time;
            }

            updateSensorStatus(m_imuHealth, sensor_id, has_data, AlarmType::SENSOR_FAILURE_IMU);
        }
    }

    void FDIR::checkGNSSHealth()
    {
        using namespace std::chrono;

        for (size_t i = 0; i < m_gnssQueues.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            auto gnss_data = m_gnssQueues[i].get().pop_all();
            bool has_data = !gnss_data.empty();

            if (has_data)
            {
                // Update last data time to most recent
                auto latest_time = std::max_element(gnss_data.begin(), gnss_data.end(),
                                                    [](const auto &a, const auto &b)
                                                    { return a.m_timestamp < b.m_timestamp; })
                                       ->m_timestamp;
                m_gnssHealth[sensor_id].m_lastDataTime = latest_time;
            }

            updateSensorStatus(m_gnssHealth, sensor_id, has_data, AlarmType::SENSOR_FAILURE_GNSS);
        }
    }

    void FDIR::updateSensorStatus(std::unordered_map<int, SensorHealthStatus> &health_map,
                                  int sensor_id, bool has_data, AlarmType alarm_type)
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();
        auto &status = health_map[sensor_id];
        std::string sensor_type = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? "IMU" : "GNSS";
        if (has_data)
        {
            TRC_DBG("FDIR: Sensor " + std::to_string(sensor_id) +
                    " has produced data at " + std::to_string(duration_cast<milliseconds>(current_time - status.m_lastDataTime).count()) + "ms since last check");
            if (status.m_isFailed)
            {
                TRC_INFO("FDIR: " + sensor_type + " sensor " + std::to_string(sensor_id) + " recovered");
                status.reset();
            }
        }
        else
        {
            auto timeout = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? IMU_TIMEOUT : GNSS_TIMEOUT;
            auto time_since_data = duration_cast<milliseconds>(current_time - status.m_lastDataTime);

            if (time_since_data > timeout)
            {
                status.m_consecutiveFailures++;
                if (status.m_consecutiveFailures >= MAX_CONSECUTIVE_FAILURES && !status.m_isFailed)
                {
                    status.m_isFailed = true;
                    status.m_failureTime = current_time;

                    raiseAlarm(alarm_type,
                               sensor_type + " failed (no data for " + std::to_string(MAX_CONSECUTIVE_FAILURES) +
                                   " consecutive intervals)",
                               sensor_id);
                }
                else if (status.m_isFailed)
                {
                    raiseAlarm(alarm_type,
                               sensor_type + " STILL IN FAILURE (no data for " + std::to_string(time_since_data.count()) +
                                   "ms, consecutive failures: " + std::to_string(status.m_consecutiveFailures) + ")",
                               sensor_id);
                }
            }
        }
    }

    void FDIR::raiseAlarm(AlarmType type, const std::string &message, int sensor_id)
    {
        Alarm alarm;
        alarm.m_timestamp = std::chrono::steady_clock::now();
        alarm.m_type = type;
        alarm.m_message = message;
        alarm.m_sensorId = sensor_id;

        TRC_ERROR("FDIR ALARM: [" + alarmTypeToString(type) + "]: " + alarm.toString());
        m_alarmQueue.push(std::move(alarm));
    }

    std::string FDIR::alarmTypeToString(AlarmType type)
    {
        switch (type)
        {
        case AlarmType::PROCESSOR_NO_OUTPUT:
            return "PROCESSOR_NO_OUTPUT";
        case AlarmType::SENSOR_FAILURE_IMU:
            return "SENSOR_FAILURE_IMU";
        case AlarmType::SENSOR_FAILURE_GNSS:
            return "SENSOR_FAILURE_GNSS";
        case AlarmType::PROCESSOR_INVALID_DATA:
            return "PROCESSOR_INVALID_DATA";
        case AlarmType::GNSS_DATA_OUTDATED:
            return "GNSS_DATA_OUTDATED";
        case AlarmType::SYSTEM_DEGRADED:
            return "SYSTEM_DEGRADED";
        default:
            return "UNKNOWN";
        }
    }

    void FDIR::printSystemStatus() const
    {
        std::lock_guard<std::mutex> lock(m_FDIRMutex);
        TRC_INFO("FDIR System Status:");

        for (const auto &[id, status] : m_imuHealth)
        {
            std::string state = status.m_isFailed ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  IMU[" + std::to_string(id) + "]: " + state +
                     " (failures: " + std::to_string(status.m_consecutiveFailures) + ")");
        }

        for (const auto &[id, status] : m_gnssHealth)
        {
            std::string state = status.m_isFailed ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  GNSS[" + std::to_string(id) + "]: " + state +
                     " (failures: " + std::to_string(status.m_consecutiveFailures) + ")");
        }
    }

    int FDIR::getFailedSensorCount() const
    {
        int count = 0;
        for (const auto &[id, status] : m_imuHealth)
        {
            if (status.m_isFailed)
                count++;
        }
        for (const auto &[id, status] : m_gnssHealth)
        {
            if (status.m_isFailed)
                count++;
        }
        return count;
    }

    bool FDIR::isSystemHealthy() const
    {
        return getFailedSensorCount() == 0;
    }

} // namespace fdir