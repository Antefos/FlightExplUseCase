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

static constexpr auto FDIR_PERIOD = std::chrono::milliseconds(33); // ~30Hz 1.5 processData tick

namespace fdir
{
    enum class AlarmType
    {
        PROCESSOR_NO_VALID_OUTPUT,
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
        int m_sensorId = -1;

        std::string toString() const;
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

        void printSystemStatus() const;
        int getFailedSensorCount() const;
        bool isSystemHealthy() const;

    private:
        std::atomic<bool> m_running;
        static std::mutex m_FDIRMutex;
        std::thread m_fdirThread;
        std::chrono::milliseconds m_period{FDIR_PERIOD};

        scheduler::Scheduler<processData::ProcessedData> &m_processorQueue;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> m_imuQueues;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> m_gnssQueues;
        scheduler::Scheduler<Alarm> &m_alarmQueue;

        // Simple miss counters
        std::unordered_map<int, int> m_imuMissCount;
        std::unordered_map<int, int> m_gnssMissCount;
        int m_processorMissCount;

        // Configuration constants
        static constexpr int MAX_SENSOR_MISS = 3;
        static constexpr int MAX_PROCESSOR_MISS = 5; // 5 * 20ms = 100ms

        // Modular methods
        void run();
        void checkProcessorHealth();
        void checkSensorHealth();
        void checkIMUHealth();
        void checkGNSSHealth();
        void updateSensorStatus(int sensor_id, bool has_data, 
                               std::unordered_map<int, int> &miss_count_map, 
                               AlarmType alarm_type);
        void raiseAlarm(AlarmType type, const std::string &message, int sensor_id = -1);
    };

    std::ostream &operator<<(std::ostream &os, const Alarm &alarm);

} // namespace fdir