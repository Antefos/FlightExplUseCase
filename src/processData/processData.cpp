#include "processData/processData.hpp"
#include <numeric>
#include <sstream>
#include <iomanip>
#include <algorithm>

static constexpr auto kImuMaxAge = std::chrono::milliseconds(30); // 1.5 ticks of 50Hz
static constexpr auto kGNSSMaxAge = std::chrono::milliseconds(100); // 1.5 ticks of 50Hz
static constexpr auto kNoGnssTimeout = std::chrono::seconds(1); // 1 second for GNSS data
constexpr auto kNoImuTimeout = std::chrono::milliseconds(50); //1 tick of 50Hz
namespace processData
{
    std::ostream &operator<<(std::ostream &os, const ProcessedData &data)
    {
        os << data.toString();
        return os;
    }

    DataProcessor::DataProcessor(
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues,
        scheduler::Scheduler<ProcessedData> &output_queue)
        : m_running(false), m_imuQueues(std::move(imu_queues)), m_gnssQueues(std::move(gnss_queues)),
          m_outputQueue(output_queue)
    {
        auto now = std::chrono::steady_clock::now();
        m_lastImuDataTime = now;
        m_lastGnssDataTime = now;
    }

    DataProcessor::~DataProcessor()
    {
        stop();
    }

    void DataProcessor::start()
    {
        m_running = true;
        m_processorThread = std::thread(&DataProcessor::run, this);
        TRC_DBG("DataProcessor: Started processing data");
    }

    void DataProcessor::stop()
    {
        m_running = false;
        if (m_processorThread.joinable())
        {
            m_processorThread.join();
        }
        TRC_DBG("DataProcessor: Stopped");
    }

    void DataProcessor::run()
    {
        using namespace std::chrono;
        auto start = steady_clock::now();
        auto next = start;

        while (m_running)
        {
            next += m_period;

            ProcessedData processed = processCurrentTick();

            TRC_INFO("DataProcessor: " + processed.toString());
            m_outputQueue.push(std::move(processed));

            std::this_thread::sleep_until(next);
        }
    }

    ProcessedData DataProcessor::processCurrentTick()
    {
        using namespace std::chrono;
        auto current_time = steady_clock::now();

        ProcessedData result;
        result.m_timestamp = current_time;

        // Collect all IMU data from queues
        std::vector<sensors::data::IMUData> all_imu_data;
        for (auto &queue_ref : m_imuQueues)
        {
            auto imu_data = queue_ref.get().pop_all();
            all_imu_data.insert(all_imu_data.end(),
                                std::make_move_iterator(imu_data.begin()),
                                std::make_move_iterator(imu_data.end()));
        }

        // Collect all GNSS data from queues
        std::vector<sensors::data::GNSSData> all_gnss_data;
        for (auto &queue_ref : m_gnssQueues)
        {
            auto gnss_data = queue_ref.get().pop_all();
            all_gnss_data.insert(all_gnss_data.end(),
                                 std::make_move_iterator(gnss_data.begin()),
                                 std::make_move_iterator(gnss_data.end()));
        }

        // Process IMU data
        averageIMUData(all_imu_data, result);

        // Process GNSS data
        processGNSSData(all_gnss_data, result);

        // Check for missing data flags
        result.m_missingImuData = all_imu_data.empty() &&
                      duration_cast<milliseconds>(current_time - m_lastImuDataTime) > kNoImuTimeout;

        if (duration_cast<milliseconds>(current_time - m_lastGnssDataTime) > kGNSSMaxAge)
        {
            // If no GNSS data received for more than kGNSSMaxAge, set missing flag
            result.m_missingGnssData = true;
        }
        else
        {
            result.m_missingGnssData = all_gnss_data.empty() &&
                                       duration_cast<milliseconds>(current_time - m_lastGnssDataTime) > kNoGnssTimeout;
        }
        return result;
    }

    void DataProcessor::averageIMUData(const std::vector<sensors::data::IMUData> &imu_data, ProcessedData &output)
    {
        using namespace std::chrono;
        auto current_time = output.m_timestamp;

        // Filter out outdated IMU data (older than 50ms for 100Hz sensors)
        std::vector<sensors::data::IMUData> valid_imu;
        for (const auto &data : imu_data)
        {
            if (!isDataOutdated(data.m_timestamp, current_time, kImuMaxAge))
            {
                valid_imu.push_back(data);
            }
        }

        if (!valid_imu.empty())
        {
            m_lastImuDataTime = current_time;

            // Average the valid IMU readings
            double sum_rate[3] = {0.0, 0.0, 0.0};
            for (const auto &data : valid_imu)
            {
                for (int i = 0; i < 3; ++i)
                {
                    sum_rate[i] += data.m_rate[i];
                }
            }

            for (int i = 0; i < 3; ++i)
            {
                output.m_avgRateIMU[i] = sum_rate[i] / valid_imu.size();
            }

            output.m_hasValidImu = true;
            output.m_validImuCount = static_cast<int>(valid_imu.size());
        }
        else
        {
            output.m_hasValidImu = false;
            output.m_validImuCount = 0;
        }
    }

    void DataProcessor::processGNSSData(const std::vector<sensors::data::GNSSData> &gnss_data, ProcessedData &output)
    {
        using namespace std::chrono;
        auto current_time = output.m_timestamp;

        // Find the most recent GNSS data
        if (!gnss_data.empty())
        {
            auto latest_gnss = std::max_element(gnss_data.begin(), gnss_data.end(),
                                                [](const sensors::data::GNSSData &a, const sensors::data::GNSSData &b)
                                                {
                                                    return a.m_timestamp < b.m_timestamp;
                                                });

            m_lastGnssData = *latest_gnss;
            m_lastGnssDataTime = current_time;
        }

        // Use the most recent GNSS data (either from this tick or stored)
        if (m_lastGnssData)
        {
            for (int i = 0; i < 3; ++i)
            {
                output.m_avgPositionGNSS[i] = m_lastGnssData->m_position[i];
            }
            output.m_gnssTimestamp = m_lastGnssData->m_timestamp;
            output.m_hasValidGnss = true;

            // Check if GNSS data is outdated (older than 3 tick)
            output.m_gnssOutdated = isDataOutdated(m_lastGnssData->m_timestamp, current_time, kGNSSMaxAge);

            if (output.m_gnssOutdated)
            {
                TRC_WARN("DataProcessor: GNSS data is outdated (>1s old)");
            }
        }
        else
        {
            output.m_hasValidGnss = false;
            output.m_gnssOutdated = false;
        }
    }

    bool DataProcessor::isDataOutdated(const std::chrono::steady_clock::time_point &data_time,
                                       const std::chrono::steady_clock::time_point &current_time,
                                       std::chrono::milliseconds max_age)
    {
        auto age = std::chrono::duration_cast<std::chrono::milliseconds>(current_time - data_time);
        return age > max_age;
    }

    std::string ProcessedData::toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);
        oss << "ProcessedData{";

        if (m_hasValidImu)
        {
            oss << "IMU_avg=[" << m_avgRateIMU[0] << "," << m_avgRateIMU[1] << "," << m_avgRateIMU[2]
                << "], count=" << m_validImuCount;
        }
        else
        {
            oss << "IMU=INVALID";
        }

        if (m_hasValidGnss)
        {
            oss << ", GNSS=[" << m_avgPositionGNSS[0] << "," << m_avgPositionGNSS[1] << "," << m_avgPositionGNSS[2] << "]";
            if (m_gnssOutdated)
                oss << "(OUTDATED)";
        }
        else
        {
            oss << ", GNSS=INVALID";
        }

        if (m_missingImuData)
            oss << ", FLAG:NO_IMU";
        if (m_missingGnssData)
            oss << ", FLAG:NO_GNSS";

        oss << "}";
        return oss.str();
    }

} // namespace processData