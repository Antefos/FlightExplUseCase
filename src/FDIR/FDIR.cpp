#include "FDIR/FDIR.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace fdir
{
    std::mutex FDIR::FDIRmutex_;
    std::string Alarm::toString() const
    {
        std::ostringstream oss;
        oss << "{type=[" << static_cast<int>(type) << "] " << FDIR::alarmTypeToString(type);
        if (sensor_id >= 0)
        {
            oss << ", sensor_id=" << sensor_id;
        }
        oss << ", msg=\"" << message << "\"}";
        return oss.str();
    }

    std::ostream &operator<<(std::ostream &os, const Alarm &alarm)
    {
        os << alarm.toString();
        return os;
    }

    FDIR::FDIR(scheduler::Scheduler<processData::ProcessedData> &processor_queue,
               std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
               std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> gnss_queues,
               scheduler::Scheduler<Alarm> &alarm_queue)
        : running_(false), processor_queue_(processor_queue),
          imu_queues_(std::move(imu_queues)), m_gnss_buffer(std::move(gnss_queues)),
          alarm_queue_(alarm_queue)
    {
        auto now = std::chrono::steady_clock::now();
        last_processor_output_ = now;
        last_check_time_ = now;

        // Initialize IMU health status
        for (size_t i = 0; i < imu_queues_.size(); ++i)
        {
            SensorHealthStatus status;
            status.sensor_id = static_cast<int>(i + 1);
            status.last_data_time = now;
            imu_health_[status.sensor_id] = status;
        }

        // Initialize GNSS health status
        for (size_t i = 0; i < gnss_queues_.size(); ++i)
        {
            SensorHealthStatus status;
            status.sensor_id = static_cast<int>(i + 1);
            status.last_data_time = now;
            gnss_health_[status.sensor_id] = status;
        }
    }

    FDIR::~FDIR()
    {
        stop();
    }

    void FDIR::start()
    {
        running_ = true;
        fdir_thread_ = std::thread(&FDIR::run, this);
        TRC_INFO("FDIR: Started fault detection and isolation system");
    }

    void FDIR::stop()
    {
        running_ = false;
        if (fdir_thread_.joinable())
        {
            fdir_thread_.join();
        }
        TRC_INFO("FDIR: Stopped");
    }

    void FDIR::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto period = 20ms; // Run FDIR at 50Hz (same as processor)
        auto next = start;

        while (running_)
        {
            next += period;
            auto current_time = steady_clock::now();

            // Check processor health
            checkProcessorHealth();

            // Check sensor health
            checkSensorHealth();

            last_check_time_ = current_time;
            std::this_thread::sleep_until(next);
        }
    }

    void FDIR::checkProcessorHealth()
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();

        // Check if processor has produced output recently
        auto processed_data = processor_queue_.pop_all();
        if (!processed_data.empty())
        {
            last_processor_output_ = current_time;

            // Check the latest processed data for validity issues
            const auto &latest = processed_data.back();

            if (!latest.has_valid_imu && !latest.missing_imu_data)
            {
                raiseAlarm(AlarmType::PROCESSOR_INVALID_DATA,
                           "Processor output lacks valid IMU data");
            }

            if (latest.gnss_outdated)
            {
                raiseAlarm(AlarmType::GNSS_DATA_OUTDATED,
                           "GNSS data is outdated (>1s old)");
            }

            if (latest.missing_imu_data || latest.missing_gnss_data)
            {
                raiseAlarm(AlarmType::PROCESSOR_INVALID_DATA,
                           "Processor flagged missing sensor data");
            }
        }
        else
        {
            // No processor output received
            auto time_since_last = duration_cast<milliseconds>(current_time - last_processor_output_);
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

        for (size_t i = 0; i < imu_queues_.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            auto imu_data = imu_queues_[i].get().pop_all();
            bool has_data = !imu_data.empty();

            if (has_data)
            {
                // Update last data time to most recent
                auto latest_time = std::max_element(imu_data.begin(), imu_data.end(),
                                                    [](const auto &a, const auto &b)
                                                    { return a.timestamp < b.timestamp; })
                                       ->timestamp;
                imu_health_[sensor_id].last_data_time = latest_time;
            }

            updateSensorStatus(imu_health_, sensor_id, has_data, AlarmType::SENSOR_FAILURE_IMU);
        }
    }

    void FDIR::checkGNSSHealth()
    {
        using namespace std::chrono;


            std::vector<sensors::data::GNSSData> gnss_data;
        gnss_data.reserve(10);
        for (size_t i = 0; i < gnss_queues_.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            // auto gnss_data = gnss_queues_[i].get().pop_all();
            m_gnss_buffer[i].get().read(gnss_data); // Read from the buffer
            bool has_data = !gnss_data.empty();

            if (has_data)
            {
                // Update last data time to most recent
                auto latest_time = std::max_element(gnss_data.begin(), gnss_data.end(),
                                                    [](const auto &a, const auto &b)
                                                    { return a.timestamp < b.timestamp; })
                                       ->timestamp;
                gnss_health_[sensor_id].last_data_time = latest_time;
            }

            updateSensorStatus(gnss_health_, sensor_id, has_data, AlarmType::SENSOR_FAILURE_GNSS);
        }
    }

    void FDIR::updateSensorStatus(std::unordered_map<int, SensorHealthStatus> &health_map,
                                  int sensor_id, bool has_data, AlarmType alarm_type)
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();
        auto &status = health_map[sensor_id];
        // TRC_DBG("FDIR: Checking sensor " + std::to_string(sensor_id) +
        //           " for " + alarmTypeToString(alarm_type));
        std::string sensor_type = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? "IMU" : "GNSS";
        if (has_data)
        {
            TRC_DBG("FDIR: Sensor " + std::to_string(sensor_id) +
                    " has produced data at " + std::to_string(duration_cast<milliseconds>(current_time - status.last_data_time).count()) + "ms since last check");
            // Sensor is producing data - reset failure count
            if (status.is_failed)
            {
                TRC_INFO("FDIR: " + sensor_type + " sensor " + std::to_string(sensor_id) + " recovered");
                status.reset();
            }
        }
        else
        {
            // No data from sensor - check timeout
            auto timeout = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? IMU_TIMEOUT : GNSS_TIMEOUT;
            auto time_since_data = duration_cast<milliseconds>(current_time - status.last_data_time);
            // TRC_DBG("FDIR: Sensor " + std::to_string(sensor_id) +
            //           " has not produced data for " + std::to_string(time_since_data.count()) + "ms");

            if (time_since_data > timeout)
            {
                status.consecutive_failures++;
                // TRC_DBG("FDIR: Sensor " + std::to_string(sensor_id) +
                //               " has not produced data for " + std::to_string(time_since_data.count()) + "ms"
                //           << "consecutive failures: " + std::to_string(status.consecutive_failures));

                if (status.consecutive_failures >= MAX_CONSECUTIVE_FAILURES && !status.is_failed)
                {
                    // Sensor has failed
                    status.is_failed = true;
                    status.failure_time = current_time;

                    raiseAlarm(alarm_type,
                               sensor_type + " failed (no data for " + std::to_string(MAX_CONSECUTIVE_FAILURES) +
                                   " consecutive intervals)",
                               sensor_id);
                }
                else if (status.is_failed)
                {
                    raiseAlarm(alarm_type,
                               sensor_type + " STILL IN FAILURE (no data for " + std::to_string(time_since_data.count()) +
                                   "ms, consecutive failures: " + std::to_string(status.consecutive_failures) + ")",
                               sensor_id);
                }
            }
        }
    }

    void FDIR::raiseAlarm(AlarmType type, const std::string &message, int sensor_id)
    {
        Alarm alarm;
        alarm.timestamp = std::chrono::steady_clock::now();
        alarm.type = type;
        alarm.message = message;
        alarm.sensor_id = sensor_id;

        TRC_ERROR("FDIR ALARM: [" + alarmTypeToString(type) + "]: " + alarm.toString());
        alarm_queue_.push(std::move(alarm));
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
        std::lock_guard<std::mutex> lock(FDIRmutex_);
        TRC_INFO("FDIR System Status:");

        // IMU status
        for (const auto &[id, status] : imu_health_)
        {
            std::string state = status.is_failed ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  IMU[" + std::to_string(id) + "]: " + state +
                     " (failures: " + std::to_string(status.consecutive_failures) + ")");
        }

        // GNSS status
        for (const auto &[id, status] : gnss_health_)
        {
            std::string state = status.is_failed ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  GNSS[" + std::to_string(id) + "]: " + state +
                     " (failures: " + std::to_string(status.consecutive_failures) + ")");
        }
    }

    int FDIR::getFailedSensorCount() const
    {
        int count = 0;
        for (const auto &[id, status] : imu_health_)
        {
            if (status.is_failed)
                count++;
        }
        for (const auto &[id, status] : gnss_health_)
        {
            if (status.is_failed)
                count++;
        }
        return count;
    }

    bool FDIR::isSystemHealthy() const
    {
        return getFailedSensorCount() == 0;
    }

} // namespace fdir