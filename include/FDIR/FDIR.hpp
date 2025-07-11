#pragma once
#include "BaseComponent.hpp"
#include "processSensor/DataSensorProcessor.hpp"
#include "sensors/data/sensorData.hpp"
#include "taskqueue/TaskQueue.hpp"
#include "logger/TraceLogger.hpp"
#include <vector>
#include <chrono>
#include <atomic>
#include <thread>
#include <unordered_map>

static constexpr auto FDIR_PERIOD = std::chrono::milliseconds(20);  // 50Hz 1 processSensor tick

namespace fdir
{
enum class AlarmType { PROCESSOR_NO_VALID_OUTPUT, SENSOR_FAILURE_IMU, SENSOR_FAILURE_GNSS };

struct Alarm {
    std::chrono::steady_clock::time_point m_timestamp;
    AlarmType m_type;
    std::string m_message;
    int m_sensorId = -1;

    std::string toString() const;
};

class FDIR : public BaseComponent
{
   public:
    static std::string alarmTypeToString(AlarmType type);

    FDIR(taskqueue::TaskQueue<processSensor::ProcessedData>& processor_queue,
         std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> imu_queues,
         std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> gnss_queues,
         taskqueue::TaskQueue<Alarm>& alarm_queue);

    ~FDIR() override;

    void printSystemStatus() const;
    int getFailedSensorCount() const;
    bool isSystemHealthy() const;

   private:
    taskqueue::TaskQueue<processSensor::ProcessedData>& m_processorQueue;
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> m_imuQueues;
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> m_gnssQueues;
    taskqueue::TaskQueue<Alarm>& m_alarmQueue;

    // Simple miss counters
    std::unordered_map<int, int> m_imuMissCount;
    std::unordered_map<int, int> m_gnssMissCount;
    int m_processorMissCount;

    // Last processed data timestamp for time-based missing-data detection
    std::chrono::steady_clock::time_point m_lastProcessedDataTimestamp;
    std::unordered_map<int, std::chrono::steady_clock::time_point> m_imuLastTimestamp;
    std::unordered_map<int, std::chrono::steady_clock::time_point> m_gnssLastTimestamp;

    // Configuration constants
    static constexpr int MAX_SENSOR_MISS = 3;
    static constexpr auto PROCESSOR_NOMINAL_PERIOD = std::chrono::milliseconds(20);
    static constexpr auto IMU_NOMINAL_PERIOD = std::chrono::milliseconds(10);
    static constexpr auto GNSS_NOMINAL_PERIOD = std::chrono::milliseconds(50);

    // Modular methods
    void run() override;
    void checkProcessorHealth();
    void checkSensorHealth();
    void checkIMUHealth();
    void checkGNSSHealth();
    void updateSensorStatus(int sensor_id, bool has_data, std::unordered_map<int, int>& miss_count_map, AlarmType alarm_type);
    void raiseAlarm(AlarmType type, const std::string& message, int sensor_id = -1);
};

std::ostream& operator<<(std::ostream& os, const Alarm& alarm);

}  // namespace fdir