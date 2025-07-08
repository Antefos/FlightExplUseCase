#include "processData/processData.hpp"
#include <numeric>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace processData
{
    std::string ProcessedData::toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);
        oss << "ProcessedData{";

        if (has_valid_imu)
        {
            oss << "IMU_avg=[" << avg_rateIMU[0] << "," << avg_rateIMU[1] << "," << avg_rateIMU[2]
                << "], count=" << valid_imu_count;
        }
        else
        {
            oss << "IMU=INVALID";
        }

        if (has_valid_gnss)
        {
            oss << ", GNSS=[" << avg_positionGNSS[0] << "," << avg_positionGNSS[1] << "," << avg_positionGNSS[2] << "]";
            if (gnss_outdated)
                oss << "(OUTDATED)";
        }
        else
        {
            oss << ", GNSS=MISSING";
        }

        if (missing_imu_data)
            oss << ", FLAG:NO_IMU";
        if (missing_gnss_data)
            oss << ", FLAG:NO_GNSS";

        oss << "}";
        return oss.str();
    }

    std::ostream &operator<<(std::ostream &os, const ProcessedData &data)
    {
        os << data.toString();
        return os;
    }

    DataProcessor::DataProcessor(
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
        std::vector<std::reference_wrapper<sensorDataBuffer::SensorDataBuffer<sensors::data::GNSSData>>> gnss_queues,
        scheduler::Scheduler<ProcessedData> &output_queue)
        : running_(false), imu_queues_(std::move(imu_queues)), m_gnss_buffer(std::move(gnss_queues)),
          output_queue_(output_queue)
    {
        auto now = std::chrono::steady_clock::now();
        last_imu_data_time_ = now;
        last_gnss_data_time_ = now;
    }

    DataProcessor::~DataProcessor()
    {
        stop();
    }

    void DataProcessor::start()
    {
        running_ = true;
        processor_thread_ = std::thread(&DataProcessor::run, this);
        TRC_INFO("DataProcessor: Started processing at 50Hz");
    }

    void DataProcessor::stop()
    {
        running_ = false;
        if (processor_thread_.joinable())
        {
            processor_thread_.join();
        }
        TRC_INFO("DataProcessor: Stopped");
    }

    void DataProcessor::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto period = 20ms; // 50Hz
        auto next = start;

        while (running_)
        {
            next += period;

            // Process current tick
            ProcessedData processed = processCurrentTick();

            // Log and output processed data
            TRC_DBG("DataProcessor: " + processed.toString());
            output_queue_.push(std::move(processed));

            std::this_thread::sleep_until(next);
        }
    }

    ProcessedData DataProcessor::processCurrentTick()
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();

        ProcessedData result;
        result.timestamp = current_time;

        // Collect all IMU data from queues
        std::vector<sensors::data::IMUData> all_imu_data;
        for (auto &queue_ref : imu_queues_)
        {
            auto imu_data = queue_ref.get().pop_all();
            all_imu_data.insert(all_imu_data.end(),
                                std::make_move_iterator(imu_data.begin()),
                                std::make_move_iterator(imu_data.end()));
        }

        // Collect all GNSS data from queues
        std::vector<sensors::data::GNSSData> all_gnss_data;
        all_gnss_data.reserve(10);

        for (auto &queue_ref : m_gnss_buffer)
        {
            // auto gnss_data = queue_ref.get().pop_all();
            queue_ref.get().read(all_gnss_data);
            // all_gnss_data.insert(all_gnss_data.end(),
            //                      std::make_move_iterator(gnss_data.begin()),
            //                      std::make_move_iterator(gnss_data.end()));
        }

        // Process IMU data
        averageIMUData(all_imu_data, result);

        // Process GNSS data
        processGNSSData(all_gnss_data, result);

        // Check for missing data flags
        // antefos fix timings use const expressions for clarity
        result.missing_imu_data = all_imu_data.empty() &&
                                  duration_cast<milliseconds>(current_time - last_imu_data_time_).count() > 100; // No IMU for >100ms

        if (duration_cast<milliseconds>(current_time - last_gnss_data_time_).count() > 200)
        {

            result.missing_gnss_data = all_gnss_data.empty() &&
                                       duration_cast<milliseconds>(current_time - last_gnss_data_time_).count() > 200; // No GNSS for >200
        }
        return result;
    }

    void DataProcessor::averageIMUData(const std::vector<sensors::data::IMUData> &imu_data, ProcessedData &output)
    {
        using namespace std::chrono;
        auto current_time = output.timestamp;

        // Filter out outdated IMU data (older than 50ms for 100Hz sensors)
        std::vector<sensors::data::IMUData> valid_imu;
        for (const auto &data : imu_data)
        {
            if (!isDataOutdated(data.timestamp, current_time, 50ms))
            {
                valid_imu.push_back(data);
            }
        }

        if (!valid_imu.empty())
        {
            // Update last received time
            last_imu_data_time_ = current_time;

            // Average the valid IMU readings
            double sum_rate[3] = {0.0, 0.0, 0.0};
            for (const auto &data : valid_imu)
            {
                for (int i = 0; i < 3; ++i)
                {
                    sum_rate[i] += data.rate[i];
                }
            }

            for (int i = 0; i < 3; ++i)
            {
                output.avg_rateIMU[i] = sum_rate[i] / valid_imu.size();
            }

            output.has_valid_imu = true;
            output.valid_imu_count = static_cast<int>(valid_imu.size());
        }
        else
        {
            output.has_valid_imu = false;
            output.valid_imu_count = 0;
        }
    }

    void DataProcessor::processGNSSData(const std::vector<sensors::data::GNSSData> &gnss_data, ProcessedData &output)
    {
        using namespace std::chrono;
        auto current_time = output.timestamp;

        // Find the most recent GNSS data
        if (!gnss_data.empty())
        {
            auto latest_gnss = std::max_element(gnss_data.begin(), gnss_data.end(),
                                                [](const sensors::data::GNSSData &a, const sensors::data::GNSSData &b)
                                                {
                                                    return a.timestamp < b.timestamp;
                                                });

            last_gnss_data_ = *latest_gnss;
            last_gnss_data_time_ = current_time;
        }

        // Use the most recent GNSS data (either from this tick or stored)
        if (last_gnss_data_)
        {
            for (int i = 0; i < 3; ++i)
            {
                output.avg_positionGNSS[i] = last_gnss_data_->position[i];
            }
            output.gnss_timestamp = last_gnss_data_->timestamp;
            output.has_valid_gnss = true;

            // Check if GNSS data is outdated (older than 1s)
            output.gnss_outdated = isDataOutdated(last_gnss_data_->timestamp, current_time, 1000ms);

            if (output.gnss_outdated)
            {
                TRC_WARN("DataProcessor: GNSS data is outdated (>1s old)");
            }
        }
        else
        {
            output.has_valid_gnss = false;
            output.gnss_outdated = false;
        }
    }

    bool DataProcessor::isDataOutdated(const std::chrono::steady_clock::time_point &data_time,
                                       const std::chrono::steady_clock::time_point &current_time,
                                       std::chrono::milliseconds max_age)
    {
        auto age = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - data_time);
        return age > max_age;
    }

} // namespace processData