#pragma once

#include "sensors/data/sensorData.hpp"
#include "scheduler/Scheduler.hpp"
#include "logger/TraceLogger.hpp"
#include <vector>
#include <chrono>
#include <atomic>
#include <thread>
#include <optional>
#include <memory>

static constexpr auto PROCESS_DATA_PERIOD = std::chrono::milliseconds(20); //50Hz
namespace processData
{
    struct ProcessedData
    {
        std::chrono::steady_clock::time_point m_timestamp;

        // Averaged IMU data
        bool m_hasValidImu = false;
        double m_avgRateIMU[3] = {0.0, 0.0, 0.0};
        int m_validImuCount = 0;

        // Most recent GNSS data
        bool m_hasValidGnss = false;
        bool m_gnssOutdated = false;
        double m_avgPositionGNSS[3] = {0.0, 0.0, 0.0};
        std::chrono::steady_clock::time_point m_gnssTimestamp;

        // Fault flags
        bool m_missingImuData = false;
        bool m_missingGnssData = false;

        std::string toString() const;
    };

    class DataProcessor
    {
    private:
        std::chrono::milliseconds m_period{PROCESS_DATA_PERIOD};
        std::atomic<bool> m_running;
        std::thread m_processorThread;

        // Input queues
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> m_imuQueues;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> m_gnssQueues;

        // Output queue
        scheduler::Scheduler<ProcessedData> &m_outputQueue;

        // Internal state
        std::optional<sensors::data::GNSSData> m_lastGnssData;
        std::chrono::steady_clock::time_point m_lastImuDataTime;
        std::chrono::steady_clock::time_point m_lastGnssDataTime;

        // Processing methods
        ProcessedData processCurrentTick();
        void averageIMUData(const std::vector<sensors::data::IMUData> &imu_data, ProcessedData &output);
        void processGNSSData(const std::vector<sensors::data::GNSSData> &gnss_data, ProcessedData &output);
        bool isDataOutdated(const std::chrono::steady_clock::time_point &data_time,
                            const std::chrono::steady_clock::time_point &current_time,
                            std::chrono::milliseconds max_age);

        void run();

    public:
        DataProcessor(std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
                      std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues,
                      scheduler::Scheduler<ProcessedData> &output_queue);

        ~DataProcessor();

        void start();
        void stop();
    };

    std::ostream &operator<<(std::ostream &os, const ProcessedData &data);

} // namespace processData