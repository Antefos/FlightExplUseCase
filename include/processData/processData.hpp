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
#include "sensorDataBuffer/SensorDataBuffer.hpp"
namespace processData
{
    struct ProcessedData
    {
        std::chrono::steady_clock::time_point timestamp;

        // Averaged IMU data
        bool has_valid_imu = false;
        double avg_rateIMU[3] = {0.0, 0.0, 0.0};
        int valid_imu_count = 0;

        // Most recent GNSS data
        bool has_valid_gnss = false;
        bool gnss_outdated = false;
        double avg_positionGNSS[3] = {0.0, 0.0, 0.0};
        std::chrono::steady_clock::time_point gnss_timestamp;

        // Fault flags
        bool missing_imu_data = false;
        bool missing_gnss_data = false;

        std::string toString() const;
    };

    class DataProcessor
    {
    private:
        std::atomic<bool> running_;
        std::thread processor_thread_;

        // Input queues
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues_;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues_;
        std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> m_gnss_buffer;

        // Output queue
        scheduler::Scheduler<ProcessedData> &output_queue_;

        // Internal state
        std::optional<sensors::data::GNSSData> last_gnss_data_;
        std::chrono::steady_clock::time_point last_imu_data_time_;
        std::chrono::steady_clock::time_point last_gnss_data_time_;

        // Processing methods
        ProcessedData processCurrentTick();
        void averageIMUData(const std::vector<sensors::data::IMUData> &imu_data, ProcessedData &output);
        void processGNSSData(const std::vector<sensors::data::GNSSData> &gnss_data, ProcessedData &output);
        bool isDataOutdated(const std::chrono::steady_clock::time_point &data_time,
                            const std::chrono::steady_clock::time_point &current_time,
                            std::chrono::milliseconds max_age);

    public:
        DataProcessor(std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
                      std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> gnss_buffer,
                      scheduler::Scheduler<ProcessedData> &output_queue);

        ~DataProcessor();

        void start();
        void stop();
        void run();
    };

    std::ostream &operator<<(std::ostream &os, const ProcessedData &data);

} // namespace processData