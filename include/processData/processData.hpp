#pragma once

#include "sensors/data/sensorData.hpp"
#include "scheduler/Scheduler.hpp"
#include "logger/TraceLogger.hpp"
#include <vector>
#include <chrono>
#include <atomic>
#include <thread>
#include <optional>

static constexpr auto PROCESS_DATA_PERIOD = std::chrono::milliseconds(20); //50Hz

namespace processData
{
    struct ProcessedData
    {
        std::chrono::steady_clock::time_point m_timestamp;

        // IMU data
        bool m_hasValidImu = false;
        double m_avgRateIMU[3] = {0.0, 0.0, 0.0};
        int m_validImuCount = 0;

        // GNSS data
        bool m_hasValidGnss = false;
        bool m_gnssOutdated = false;
        double m_avgPositionGNSS[3] = {0.0, 0.0, 0.0};
        std::chrono::steady_clock::time_point m_gnssTimestamp;

        std::string toString() const;
    };

    class DataProcessor
    {
    private:
        std::chrono::milliseconds m_period{PROCESS_DATA_PERIOD};
        std::atomic<bool> m_running;
        std::thread m_processorThread;

        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> m_imuQueues;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> m_gnssQueues;
        scheduler::Scheduler<ProcessedData> &m_outputQueue;

        // Consistent approach: use std::optional for both sensors with proper data types
        std::optional<sensors::data::IMUData> m_lastValidImuData;
        std::optional<sensors::data::GNSSData> m_lastGnssData;

        void run();
        ProcessedData processCurrentTick();
        void processIMUData(ProcessedData &output);
        void processGNSSData(ProcessedData &output);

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