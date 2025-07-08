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
        std::chrono::steady_clock::time_point timestamp;
        AlarmType type;
        std::string message;
        int sensor_id = -1;  // For sensor-specific alarms
        
        std::string toString() const;
    };
    
    struct SensorHealthStatus
    {
        int sensor_id;
        std::chrono::steady_clock::time_point last_data_time;
        int consecutive_failures = 0;
        bool is_failed = false;
        std::chrono::steady_clock::time_point failure_time;
        
        void reset() {
            consecutive_failures = 0;
            is_failed = false;
        }
    };
    
    class FDIR
    {
    private:
        std::atomic<bool> running_;
        static std::mutex FDIRmutex_;
        std::thread fdir_thread_;
        
        // Input queues for monitoring
        scheduler::Scheduler<processData::ProcessedData>& processor_queue_;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues_;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues_;
        std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> m_gnss_buffer;
        
        // Output queue for alarms
        scheduler::Scheduler<Alarm>& alarm_queue_;
        
        // Health monitoring state
        std::unordered_map<int, SensorHealthStatus> imu_health_;
        std::unordered_map<int, SensorHealthStatus> gnss_health_;
        
        std::chrono::steady_clock::time_point last_processor_output_;
        std::chrono::steady_clock::time_point last_check_time_;
        
        // Configuration
        static constexpr int MAX_CONSECUTIVE_FAILURES = 3;
        static constexpr std::chrono::milliseconds PROCESSOR_TIMEOUT{100};  // 100ms for 50Hz processor
        static constexpr std::chrono::milliseconds IMU_TIMEOUT{50};         // 50ms for 100Hz IMU
        static constexpr std::chrono::milliseconds GNSS_TIMEOUT{100};       // 100ms for 20Hz GNSS
        
        // Internal methods
        void checkProcessorHealth();
        void checkSensorHealth();
        void checkIMUHealth();
        void checkGNSSHealth();
        void updateSensorStatus(std::unordered_map<int, SensorHealthStatus>& health_map,
                               int sensor_id, bool has_data, AlarmType alarm_type);
        void raiseAlarm(AlarmType type, const std::string& message, int sensor_id = -1);
                
    public:
        static std::string alarmTypeToString(AlarmType type);

        FDIR(scheduler::Scheduler<processData::ProcessedData>& processor_queue,
             std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
                     std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> gnss_buffer,
             scheduler::Scheduler<Alarm>& alarm_queue);
        
        ~FDIR();
        
        void start();
        void stop();
        void run();
        
        // Status reporting
        void printSystemStatus() const;
        int getFailedSensorCount() const;
        bool isSystemHealthy() const;
    };
    
    std::ostream& operator<<(std::ostream& os, const Alarm& alarm);
    
} // namespace fdir