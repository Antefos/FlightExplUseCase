#include "processData/processData.hpp"
#include <numeric>
#include <sstream>
#include <iomanip>
#include <algorithm>

static constexpr auto kImuMaxAge = std::chrono::milliseconds(30); // Max age for IMU data
static constexpr auto kGnssMaxAge = std::chrono::seconds(1); // 1 second for GNSS staleness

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
        auto next = steady_clock::now();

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
        auto current_time = std::chrono::steady_clock::now();

        ProcessedData result;
        result.m_timestamp = current_time;

        // Process IMU and GNSS data
        processIMUData(result);
        processGNSSData(result);

        return result;
    }

    void DataProcessor::processIMUData(ProcessedData &output)
    {
        // Collect fresh IMU data directly
        std::vector<sensors::data::IMUData> fresh_imu;
        
        for (auto &queue_ref : m_imuQueues)
        {
            auto imu_data = queue_ref.get().pop_all();
            for (const auto &data : imu_data)
            {
                auto age = std::chrono::duration_cast<std::chrono::milliseconds>(
                    output.m_timestamp - data.m_timestamp);
                if (age <= kImuMaxAge)
                {
                    fresh_imu.push_back(std::move(data));
                }
            }
        }

        if (!fresh_imu.empty())
        {
            // Average fresh IMU readings
            double sum_rate[3] = {0.0, 0.0, 0.0};
            for (const auto &data : fresh_imu)
            {
                for (int i = 0; i < 3; ++i)
                {
                    sum_rate[i] += data.m_rate[i];
                }
            }

            for (int i = 0; i < 3; ++i)
            {
                output.m_avgRateIMU[i] = sum_rate[i] / fresh_imu.size();
            }

            // Store averaged result as last valid IMU data
            sensors::data::IMUData avgImuData;
            avgImuData.m_timestamp = output.m_timestamp;
            avgImuData.m_rate[0] = output.m_avgRateIMU[0];
            avgImuData.m_rate[1] = output.m_avgRateIMU[1];
            avgImuData.m_rate[2] = output.m_avgRateIMU[2];
            avgImuData.m_id = -1; // Indicates averaged data
            
            m_lastValidImuData = avgImuData;

            output.m_hasValidImu = true;
            output.m_validImuCount = static_cast<int>(fresh_imu.size());
        }
        else
        {
            // No fresh IMU data - use last valid values for display but mark as invalid
            if (m_lastValidImuData)
            {
                for (int i = 0; i < 3; ++i)
                {
                    output.m_avgRateIMU[i] = m_lastValidImuData->m_rate[i];
                }
            }
            
            output.m_hasValidImu = false;
            output.m_validImuCount = 0;
        }
    }

    void DataProcessor::processGNSSData(ProcessedData &output)
    {
        // Find newest GNSS data directly
        for (auto &queue_ref : m_gnssQueues)
        {
            auto gnss_data = queue_ref.get().pop_all();
            for (const auto &data : gnss_data)
            {
                if (!m_lastGnssData || data.m_timestamp > m_lastGnssData->m_timestamp)
                {
                    m_lastGnssData = data;
                }
            }
        }

        if (m_lastGnssData)
        {
            // Always use last available GNSS position
            for (int i = 0; i < 3; ++i)
            {
                output.m_avgPositionGNSS[i] = m_lastGnssData->m_position[i];
            }
            output.m_gnssTimestamp = m_lastGnssData->m_timestamp;
            output.m_hasValidGnss = true;

            // Check if GNSS data is outdated
            auto age = std::chrono::duration_cast<std::chrono::milliseconds>(
                output.m_timestamp - m_lastGnssData->m_timestamp);
            output.m_gnssOutdated = (age > kGnssMaxAge);
        }
        else
        {
            output.m_hasValidGnss = false;
            output.m_gnssOutdated = false;
        }
    }

    std::string ProcessedData::toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);
        oss << "ProcessedData{";

        // Always show IMU values if available, with validity indicator
        if (m_hasValidImu)
        {
            oss << "IMU=[" << m_avgRateIMU[0] << "," << m_avgRateIMU[1] << "," << m_avgRateIMU[2]
                << "], count=" << m_validImuCount;
        }
        else
        {
            // Check if we have values to display (even if outdated)
            bool hasImuValues = (m_avgRateIMU[0] != 0.0 || m_avgRateIMU[1] != 0.0 || m_avgRateIMU[2] != 0.0);
            if (hasImuValues)
            {
                oss << "IMU=[" << m_avgRateIMU[0] << "," << m_avgRateIMU[1] << "," << m_avgRateIMU[2]
                    << "](OUTDATED)";
            }
            else
            {
                oss << "IMU=NONE";
            }
        }

        if (m_hasValidGnss)
        {
            oss << ", GNSS=[" << m_avgPositionGNSS[0] << "," << m_avgPositionGNSS[1] << "," << m_avgPositionGNSS[2] << "]";
            if (m_gnssOutdated)
                oss << "(OUTDATED)";
        }
        else
        {
            oss << ", GNSS=NONE";
        }

        oss << "}";
        return oss.str();
    }

} // namespace processData