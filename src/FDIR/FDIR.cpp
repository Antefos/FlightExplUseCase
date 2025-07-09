#include "FDIR/FDIR.hpp"
#include <sstream>

namespace fdir
{
    std::mutex FDIR::m_FDIRMutex;
    
    std::string Alarm::toString() const
    {
        std::ostringstream oss;
        oss << FDIR::alarmTypeToString(m_type);
        if (m_sensorId >= 0)
        {
            oss << " [sensor_" << m_sensorId << "]";
        }
        oss << ": " << m_message;
        return oss.str();
    }

    std::ostream &operator<<(std::ostream &os, const Alarm &alarm)
    {
        os << alarm.toString();
        return os;
    }

    FDIR::FDIR(scheduler::Scheduler<processData::ProcessedData> &processor_queue,
               std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues,
               std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues,
               scheduler::Scheduler<Alarm> &alarm_queue)
        : m_running(false), m_processorQueue(processor_queue),
          m_imuQueues(std::move(imu_queues)), m_gnssQueues(std::move(gnss_queues)),
          m_alarmQueue(alarm_queue), m_processorMissCount(0)
    {
        // Initialize sensor miss counters
        for (int i = 0; i < static_cast<int>(m_imuQueues.size()); ++i)
        {
            m_imuMissCount[i + 1] = 0;
        }
        for (int i = 0; i < static_cast<int>(m_gnssQueues.size()); ++i)
        {
            m_gnssMissCount[i + 1] = 0;
        }
    }

    FDIR::~FDIR()
    {
        stop();
    }

    void FDIR::start()
    {
        m_running = true;
        m_fdirThread = std::thread(&FDIR::run, this);
        TRC_DBG("FDIR: Started fault detection system");
    }

    void FDIR::stop()
    {
        m_running = false;
        if (m_fdirThread.joinable())
        {
            m_fdirThread.join();
        }
        TRC_DBG("FDIR: Stopped");
    }

    void FDIR::run()
    {
        using namespace std::chrono;
        auto next = steady_clock::now();

        while (m_running)
        {
            next += m_period;

            checkProcessorHealth();
            checkSensorHealth();

            std::this_thread::sleep_until(next);
        }
    }

    void FDIR::checkProcessorHealth()
    {
        auto processed_data = m_processorQueue.pop_all();
        
        if (processed_data.empty())
        {
            m_processorMissCount++;
            if (m_processorMissCount >= MAX_PROCESSOR_MISS)
            {
                raiseAlarm(AlarmType::PROCESSOR_NO_VALID_OUTPUT, 
                          "No processor output for " + std::to_string(MAX_PROCESSOR_MISS * 20) + "ms");
            }
            return;
        }

        m_processorMissCount = 0;
        const auto &latest = processed_data.back();

        // Check if processor has usable output
        bool hasUsableOutput = latest.m_hasValidImu || 
                              (latest.m_hasValidGnss && !latest.m_gnssOutdated);
        
        if (!hasUsableOutput)
        {
            raiseAlarm(AlarmType::PROCESSOR_NO_VALID_OUTPUT,
                      "No usable data (IMU invalid, GNSS old/missing)");
        }
    }

    void FDIR::checkSensorHealth()
    {
        checkIMUHealth();
        checkGNSSHealth();
    }

    void FDIR::checkIMUHealth()
    {
        for (size_t i = 0; i < m_imuQueues.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            auto imu_data = m_imuQueues[i].get().pop_all();
            
            updateSensorStatus(sensor_id, !imu_data.empty(), m_imuMissCount, AlarmType::SENSOR_FAILURE_IMU);
        }
    }

    void FDIR::checkGNSSHealth()
    {
        for (size_t i = 0; i < m_gnssQueues.size(); ++i)
        {
            int sensor_id = static_cast<int>(i + 1);
            auto gnss_data = m_gnssQueues[i].get().pop_all();
            
            updateSensorStatus(sensor_id, !gnss_data.empty(), m_gnssMissCount, AlarmType::SENSOR_FAILURE_GNSS);
        }
    }

    void FDIR::updateSensorStatus(int sensor_id, bool has_data, 
                                  std::unordered_map<int, int> &miss_count_map, 
                                  AlarmType alarm_type)
    {
        if (has_data)
        {
            miss_count_map[sensor_id] = 0;
        }
        else
        {
            miss_count_map[sensor_id]++;
            if (miss_count_map[sensor_id] >= MAX_SENSOR_MISS)
            {
                std::string sensor_type = (alarm_type == AlarmType::SENSOR_FAILURE_IMU) ? "IMU" : "GNSS";
                raiseAlarm(alarm_type,
                          sensor_type + " no data for " + std::to_string(MAX_SENSOR_MISS) + " intervals",
                          sensor_id);
            }
        }
    }

    void FDIR::raiseAlarm(AlarmType type, const std::string &message, int sensor_id)
    {
        Alarm alarm;
        alarm.m_timestamp = std::chrono::steady_clock::now();
        alarm.m_type = type;
        alarm.m_message = message;
        alarm.m_sensorId = sensor_id;

        m_alarmQueue.push(std::move(alarm));
    }

    std::string FDIR::alarmTypeToString(AlarmType type)
    {
        switch (type)
        {
        case AlarmType::PROCESSOR_NO_VALID_OUTPUT:
            return "PROCESSOR_NO_VALID_OUTPUT";
        case AlarmType::SENSOR_FAILURE_IMU:
            return "IMU_FAILURE";
        case AlarmType::SENSOR_FAILURE_GNSS:
            return "GNSS_FAILURE";
        case AlarmType::PROCESSOR_INVALID_DATA:
            return "PROCESSOR_INVALID_DATA";
        case AlarmType::GNSS_DATA_OUTDATED:
            return "GNSS_OUTDATED";
        case AlarmType::SYSTEM_DEGRADED:
            return "SYSTEM_DEGRADED";
        default:
            return "UNKNOWN";
        }
    }

    void FDIR::printSystemStatus() const
    {
        std::lock_guard<std::mutex> lock(m_FDIRMutex);
        TRC_INFO("FDIR System Status:");

        for (const auto &[id, missCount] : m_imuMissCount)
        {
            std::string state = (missCount >= MAX_SENSOR_MISS) ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  IMU[" + std::to_string(id) + "]: " + state +
                     " (misses: " + std::to_string(missCount) + ")");
        }

        for (const auto &[id, missCount] : m_gnssMissCount)
        {
            std::string state = (missCount >= MAX_SENSOR_MISS) ? "FAILED" : "HEALTHY";
            TRC_INFO("FDIR:  GNSS[" + std::to_string(id) + "]: " + state +
                     " (misses: " + std::to_string(missCount) + ")");
        }
    }

    int FDIR::getFailedSensorCount() const
    {
        int count = 0;
        for (const auto &[id, missCount] : m_imuMissCount)
        {
            if (missCount >= MAX_SENSOR_MISS) count++;
        }
        for (const auto &[id, missCount] : m_gnssMissCount)
        {
            if (missCount >= MAX_SENSOR_MISS) count++;
        }
        return count;
    }

    bool FDIR::isSystemHealthy() const
    {
        return getFailedSensorCount() == 0;
    }

} // namespace fdir