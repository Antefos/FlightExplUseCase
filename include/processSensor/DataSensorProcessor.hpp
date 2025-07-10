#pragma once

#include "BaseComponent.hpp"
#include "sensors/data/sensorData.hpp"
#include "taskqueue/TaskQueue.hpp"
#include "logger/TraceLogger.hpp"
#include <vector>
#include <chrono>
#include <atomic>
#include <thread>
#include <optional>

static constexpr auto PROCESS_DATA_PERIOD = std::chrono::milliseconds(20);  // 50Hz

namespace processsensor
{
struct ProcessedData {
    std::chrono::steady_clock::time_point m_timestamp{};

    // IMU data
    bool m_hasValidImu = false;
    int m_validImuCount = 0;
    sensors::data::IMUData m_fusedImuData{};

    // GNSS data
    bool m_hasValidGnss = false;
    bool m_gnssOutdated = false;
    sensors::data::GNSSData m_latestGnssData{};

    std::string toString() const;
};

class DataSensorProcessor : public BaseComponent
{
   private:
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> m_imuQueues;
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> m_gnssQueues;
    taskqueue::TaskQueue<ProcessedData>& m_outputQueue;

    std::optional<sensors::data::IMUData> m_lastValidImuData;
    std::optional<sensors::data::GNSSData> m_lastGnssData;

    void run() override;
    ProcessedData processCurrentTick();
    void processIMUData(ProcessedData& output);
    void processGNSSData(ProcessedData& output);

   public:
    DataSensorProcessor(std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> imu_queues,
                        std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> gnss_queues,
                        taskqueue::TaskQueue<ProcessedData>& output_queue);

    ~DataSensorProcessor() override;
};

std::ostream& operator<<(std::ostream& os, const ProcessedData& data);

}  // namespace processsensor