#pragma once

#include "processData/processData.hpp"
#include "sensors/data/sensorData.hpp"
#include "scheduler/Scheduler.hpp"
#include "logger/TraceLogger.hpp"
#include <vector>
#include <chrono>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <memory>

static constexpr auto FDIR_PERIOD = std::chrono::milliseconds(50); // 20Hz
namespace fdir
{
    enum class AlarmType
    {
        PROCESSOR_NO_OUTPUT,
        SENSOR_FAILURE_IMU,
        SENSOR_FAILURE_GNSS,
        PROCESSOR_INVALID_DATA,
        GNSS_DATA_OUTDATED,
        SYSTEM_DEGRADED
    };

    struct Alarm
    {
        std::chrono::steady_clock::time_point m_timestamp;
        AlarmType m_type;
        std::string m_message;
        int m_sensorId = -1; // For sensor-specific alarms -> -1

        std::string toString() const;
    };

    struct SensorHealthStatus
    {
        int m_sensorId;
        std::chrono::steady_clock::time_point m_lastDataTime;
        int m_consecutiveFailures = 0;
        bool m_isFailed = false;
        std::chrono::steady_clock::time_point m_failureTime;

        void reset()
        {
            m_consecutiveFailures = 0;
            m_isFailed = false;
        }
    };

    class FDIR
    {
    public:
        static std::string alarmTypeToString(AlarmType type);

        FDIR(scheduler::Scheduler<processData::ProcessedData> &processor_queue,
             std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
             std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues,
             scheduler::Scheduler<Alarm> &alarm_queue);

        ~FDIR();

        void start();
        void stop();

        // Status reporting
        void printSystemStatus() const;
        int getFailedSensorCount() const;
        bool isSystemHealthy() const;

    private:
        std::atomic<bool> m_running;
        static std::mutex m_FDIRMutex;
        std::thread m_fdirThread;
        std::chrono::milliseconds m_period{FDIR_PERIOD};

        // Input queues for monitoring
        scheduler::Scheduler<processData::ProcessedData> &m_processorQueue;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> m_imuQueues;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> m_gnssQueues;

        // Output queue for alarms
        scheduler::Scheduler<Alarm> &m_alarmQueue;

        // Health monitoring state
        std::unordered_map<int, SensorHealthStatus> m_imuHealth;
        std::unordered_map<int, SensorHealthStatus> m_gnssHealth;

        std::chrono::steady_clock::time_point m_lastProcessorOutput;
        std::chrono::steady_clock::time_point m_lastCheckTime;

        // Configuration
        static constexpr int MAX_CONSECUTIVE_FAILURES = 3;
        static constexpr std::chrono::milliseconds PROCESSOR_TIMEOUT{100}; // 100ms for 50Hz processor
        static constexpr std::chrono::milliseconds IMU_TIMEOUT{30};        // 30ms for 100Hz IMU
        static constexpr std::chrono::milliseconds GNSS_TIMEOUT{100};      // 100ms for 20Hz GNSS

        // Internal methods
        void checkProcessorHealth();
        void checkSensorHealth();
        void checkIMUHealth();
        void checkGNSSHealth();
        void updateSensorStatus(std::unordered_map<int, SensorHealthStatus> &health_map,
                                int sensor_id, bool has_data, AlarmType alarm_type);
        void raiseAlarm(AlarmType type, const std::string &message, int sensor_id = -1);
        void run();
    };

    std::ostream &operator<<(std::ostream &os, const Alarm &alarm);

} // namespace fdir