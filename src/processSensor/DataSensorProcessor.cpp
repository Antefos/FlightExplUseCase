#include "processSensor/DataSensorProcessor.hpp"
#include <numeric>
#include <sstream>
#include <iomanip>
#include <algorithm>

static constexpr auto kImuMaxAge = std::chrono::milliseconds(30);  // Max age for IMU data
static constexpr auto kGnssMaxAge = std::chrono::seconds(1);       // 1 second for GNSS staleness

namespace processsensor
{
std::ostream& operator<<(std::ostream& os, const ProcessedData& data) {
    os << data.toString();
    return os;
}

DataSensorProcessor::DataSensorProcessor(std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> imu_queues,
                                         std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> gnss_queues,
                                         taskqueue::TaskQueue<ProcessedData>& output_queue)
    : BaseComponent(PROCESS_DATA_PERIOD), m_imuQueues(std::move(imu_queues)), m_gnssQueues(std::move(gnss_queues)), m_outputQueue(output_queue) {
}

DataSensorProcessor::~DataSensorProcessor() {
    stop();
}

void DataSensorProcessor::run() {
    using namespace std::chrono;
    auto next = steady_clock::now();

    while (m_running) {
        next += m_period;

        ProcessedData processed = processCurrentTick();

        TRC_INFO("DataSensorProcessor: " + processed.toString());
        m_outputQueue.push(std::move(processed));

        std::this_thread::sleep_until(next);
    }
}

ProcessedData DataSensorProcessor::processCurrentTick() {
    auto current_time = std::chrono::steady_clock::now();

    ProcessedData result;
    result.m_timestamp = current_time;

    // Process IMU and GNSS data
    processIMUData(result);
    processGNSSData(result);

    return result;
}

void DataSensorProcessor::processIMUData(ProcessedData& output) {
    std::vector<sensors::data::IMUData> fresh_imu;

    for (auto& queue_ref : m_imuQueues) {
        auto imu_data = queue_ref.get().pop_all();
        for (const auto& data : imu_data) {
            auto age = std::chrono::duration_cast<std::chrono::milliseconds>(output.m_timestamp - data.m_timestamp);
            if (age <= kImuMaxAge) {
                fresh_imu.push_back(data);
            }
        }
    }

    if (!fresh_imu.empty()) {
        // Average fresh IMU readings
        double sum_rate[3] = { 0.0, 0.0, 0.0 };
        for (const auto& data : fresh_imu) {
            for (int i = 0; i < 3; ++i) {
                sum_rate[i] += data.m_rate[i];
            }
        }
        output.m_fusedImuData.m_timestamp = output.m_timestamp;
        for (int i = 0; i < 3; ++i) {
            output.m_fusedImuData.m_rate[i] = sum_rate[i] / fresh_imu.size();
        }

        m_lastValidImuData = output.m_fusedImuData;
        output.m_validImuCount = static_cast<int>(fresh_imu.size());
        output.m_hasValidImu = true;
    }
    else {
        // No fresh IMU data - use last valid values for display but mark as invalid
        if (m_lastValidImuData) {
            output.m_fusedImuData = *m_lastValidImuData;
        }
        output.m_validImuCount = 0;
        output.m_hasValidImu = false;
    }
}

void DataSensorProcessor::processGNSSData(ProcessedData& output) {
    for (auto& queue_ref : m_gnssQueues) {
        auto gnss_data = queue_ref.get().pop_all();
        for (const auto& data : gnss_data) {
            if (!m_lastGnssData || data.m_timestamp > m_lastGnssData->m_timestamp) {
                m_lastGnssData = data;
            }
        }
    }

    if (m_lastGnssData) {
        output.m_latestGnssData = *m_lastGnssData;
        output.m_hasValidGnss = true;
        auto age = std::chrono::duration_cast<std::chrono::milliseconds>(output.m_timestamp - m_lastGnssData->m_timestamp);
        output.m_gnssOutdated = (age > kGnssMaxAge);
    }
    else {
        output.m_hasValidGnss = false;
        output.m_gnssOutdated = false;
    }
}

std::string ProcessedData::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3);
    oss << "ProcessedData{";

    if (m_hasValidImu) {
        oss << "IMU=" << m_fusedImuData.toString() << ", count=" << m_validImuCount;
    }
    else if (m_fusedImuData.m_id != 0 || m_fusedImuData.m_rate[0] != 0.0 || m_fusedImuData.m_rate[1] != 0.0 || m_fusedImuData.m_rate[2] != 0.0) {
        oss << "IMU=" << m_fusedImuData.toString() << "(OUTDATED)";
    }
    else {
        oss << "IMU=NONE";
    }

    if (m_hasValidGnss) {
        oss << ", GNSS=" << m_latestGnssData.toString();
        if (m_gnssOutdated) oss << "(OUTDATED)";
    }
    else {
        oss << ", GNSS=NONE";
    }

    oss << "}";
    return oss.str();
}

}  // namespace processsensor