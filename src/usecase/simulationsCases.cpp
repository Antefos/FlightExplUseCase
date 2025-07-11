#include "usecase/simulationsCases.hpp"

#include "sensors/data/sensorData.hpp"
#include "sensors/IMUSensor.hpp"
#include "sensors/GNSSSensor.hpp"
#include "processSensor/DataSensorProcessor.hpp"
#include "FDIR/FDIR.hpp"
#include "FDIR/AlarmMonitor.hpp"
#include "taskqueue/TaskQueue.hpp"
#include "logger/TraceLogger.hpp"

constexpr auto SIM_DURATION_S = std::chrono::seconds(10);  // Simulation duration
// Default log level for the simulation
constexpr logger::LogLevel DEFAULT_LOG_LEVEL = logger::LogLevel::INFO;

constexpr int NUM_IMU = 3;
constexpr int NUM_GNSS = 2;

namespace usecase
{
static auto always_ok = [](double) { return true; };

void SimulationController::startAllComponents(std::vector<sensors::IMUSensor>& imus,
                                              std::vector<sensors::GNSSSensor>& gnsses,
                                              processSensor::DataSensorProcessor& processSensor,
                                              fdir::FDIR& fdirSystem,
                                              fdir::AlarmMonitor& alarmFdirMonitor) {
    for (auto& gnss : gnsses) {
        gnss.start();
    }
    for (auto& imu : imus) {
        imu.start();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));  // Allow sensors to initialize
    processSensor.start();
    fdirSystem.start();
    alarmFdirMonitor.start();
}

void SimulationController::stopAllComponents(std::vector<sensors::IMUSensor>& imus,
                                             std::vector<sensors::GNSSSensor>& gnsses,
                                             processSensor::DataSensorProcessor& processSensor,
                                             fdir::FDIR& fdirSystem,
                                             fdir::AlarmMonitor& alarmFdirMonitor) {
    alarmFdirMonitor.stop();
    fdirSystem.stop();
    processSensor.stop();
    for (auto& imu : imus) {
        imu.stop();
    }
    for (auto& gnss : gnsses) {
        gnss.stop();
    }
}

void SimulationController::runSimulation(const std::string& scenario_name, const std::vector<FaultFn>& imu_faults, const std::vector<FaultFn>& gnss_faults) {
    TRC_INFO("Running " + scenario_name + " simulation...");
    logger::TraceLogger::setLogLevel(DEFAULT_LOG_LEVEL);

    // Queues for data
    taskqueue::TaskQueue<sensors::data::IMUData> imuQueues[NUM_IMU];
    taskqueue::TaskQueue<sensors::data::GNSSData> gnssQueues[NUM_GNSS];
    taskqueue::TaskQueue<processSensor::ProcessedData> processedQueue;
    taskqueue::TaskQueue<fdir::Alarm> alarmQueue;

    // Create sensors and queue references
    std::vector<sensors::IMUSensor> imus;
    std::vector<sensors::GNSSSensor> gnsses;
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::IMUData>>> imu_queues;
    std::vector<std::reference_wrapper<taskqueue::TaskQueue<sensors::data::GNSSData>>> gnss_queues;

    for (int i = 0; i < NUM_IMU; ++i) {
        imus.emplace_back(i + 1, imu_faults[i], imuQueues[i]);
        imu_queues.emplace_back(imuQueues[i]);
    }

    for (int i = 0; i < NUM_GNSS; ++i) {
        gnsses.emplace_back(i + 1, gnss_faults[i], gnssQueues[i]);
        gnss_queues.emplace_back(gnssQueues[i]);
    }

    // Create processSensor and FDIR
    processSensor::DataSensorProcessor processSensor(imu_queues, gnss_queues, processedQueue);
    fdir::FDIR fdirSystem(processedQueue, imu_queues, gnss_queues, alarmQueue);
    fdir::AlarmMonitor alarmFdirMonitor(alarmQueue);

    startAllComponents(imus, gnsses, processSensor, fdirSystem, alarmFdirMonitor);

    std::this_thread::sleep_for(SIM_DURATION_S);

    stopAllComponents(imus, gnsses, processSensor, fdirSystem, alarmFdirMonitor);
}

void SimulationController::run_nominal() {
    std::vector<FaultFn> imu_faults(NUM_IMU, always_ok);
    std::vector<FaultFn> gnss_faults(NUM_GNSS, always_ok);

    runSimulation("nominal", imu_faults, gnss_faults);
}

void SimulationController::run_imu_dropout() {

    auto imu1_fault = [](double t) { return t < 3.0; };  // IMU1 fails after 3s
    auto imu2_fault = [](double t) { return t < 6.0; };  // IMU2 fails after 6s
    auto imu3_fault = [](double t) { return t < 9.0; };  // IMU3 fails after 9s
    std::vector<FaultFn> imu_faults = { imu1_fault, imu2_fault, imu3_fault };
    std::vector<FaultFn> gnss_faults(NUM_GNSS, always_ok);

    runSimulation("IMU dropout", imu_faults, gnss_faults);
}

void SimulationController::run_gnss_dropout() {
    auto gnss1_fault = [](double t) { return (t < 4.0) || (t > 4.5); };  // GNSS1 fails 4.0-4.5s
    auto gnss2_fault = [](double t) { return (t < 6.0) || (t > 6.5); };  // GNSS2 fails 6.0-6.5s

    std::vector<FaultFn> imu_faults(NUM_IMU, always_ok);
    std::vector<FaultFn> gnss_faults = { gnss1_fault, gnss2_fault };

    runSimulation("GNSS dropout", imu_faults, gnss_faults);
}
}  // namespace usecase