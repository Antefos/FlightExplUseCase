#include "usecase/simulationsCases.hpp"

#include "sensors/data/sensorData.hpp"
#include "sensors/IMUSensor.hpp"
#include "sensors/GNSSSensor.hpp"
#include "processData/processData.hpp"
#include "FDIR/FDIR.hpp"
#include "scheduler/Scheduler.hpp"
#include "logger/TraceLogger.hpp"
#include <thread>
#include <vector>
#include <chrono>

constexpr int SLEEP_DURATION_S = 10;
constexpr int SLEEP_DURATION_MS = SLEEP_DURATION_S * 1000;
constexpr int ALARM_CHECK_INTERVAL_MS = 100; // 10Hz
constexpr logger::LogLevel DEFAULT_LOG_LEVEL = logger::LogLevel::INFO;

// Number of sensors is fixed by system requirements
constexpr int NUM_IMU = 3;
constexpr int NUM_GNSS = 2;

namespace usecase
{
    // Helper function to start alarm monitoring
    std::thread SimulationController::startAlarmMonitor(
        scheduler::Scheduler<fdir::Alarm> &alarmQueue,
        fdir::FDIR &fdir_system,
        int duration_seconds)
    {
        return std::thread([&alarmQueue, &fdir_system, duration_seconds]()
                           {
            auto start_time = std::chrono::steady_clock::now();
            while (std::chrono::steady_clock::now() - start_time < std::chrono::seconds(duration_seconds)) {
                auto alarms = alarmQueue.pop_all();
                for (const auto& alarm : alarms) {
                    auto now = std::chrono::steady_clock::now();
                    double seconds = std::chrono::duration<double>(now - start_time).count();
                    TRC_ERROR("SYSTEM ALARM: [" + std::to_string(seconds) + "s] " + alarm.toString());
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(ALARM_CHECK_INTERVAL_MS));
            } });
    }

    // Helper function to create and start all sensors
    void SimulationController::startAllSensors(
        std::vector<sensors::IMUSensor> &imus,
        std::vector<sensors::GNSSSensor> &gnsses,
        processData::DataProcessor &processor,
        fdir::FDIR &fdir_system)
    {
        for (auto &imu : imus)
        {
            imu.start();
        }
        for (auto &gnss : gnsses)
        {
            gnss.start();
        }
        processor.start();
        fdir_system.start();
    }

    // Helper function to stop all sensors
    void SimulationController::stopAllSensors(
        std::vector<sensors::IMUSensor> &imus,
        std::vector<sensors::GNSSSensor> &gnsses,
        processData::DataProcessor &processor,
        fdir::FDIR &fdir_system)
    {
        fdir_system.stop();
        processor.stop();
        for (auto &imu : imus)
        {
            imu.stop();
        }
        for (auto &gnss : gnsses)
        {
            gnss.stop();
        }
    }

    // Helper function to print final status
    void SimulationController::printFinalStatus(fdir::FDIR &fdir_system, const std::string &scenario_name)
    {
        fdir_system.printSystemStatus();
        TRC_INFO("Failed sensors: " + std::to_string(fdir_system.getFailedSensorCount()));
        TRC_INFO("System health: " + std::string(fdir_system.isSystemHealthy() ? "HEALTHY" : "DEGRADED"));
        TRC_INFO(scenario_name + " simulation completed.");
    }

    // Common simulation runner
    void SimulationController::runSimulation(
        const std::string &scenario_name,
        const std::vector<FaultFn> &imu_faults,
        const std::vector<FaultFn> &gnss_faults)
    {
        TRC_INFO("Running " + scenario_name + " simulation...");
        logger::TraceLogger::setLogLevel(DEFAULT_LOG_LEVEL);

        // Queues for data passing
        scheduler::Scheduler<sensors::data::IMUData> imuQueues[NUM_IMU];
        scheduler::Scheduler<sensors::data::GNSSData> gnssQueues[NUM_GNSS];
        scheduler::Scheduler<processData::ProcessedData> processedQueue;
        scheduler::Scheduler<fdir::Alarm> alarmQueue;

        // Create sensors and queue references
        std::vector<sensors::IMUSensor> imus;
        std::vector<sensors::GNSSSensor> gnsses;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::IMUData>>> imu_queues;
        std::vector<std::reference_wrapper<scheduler::Scheduler<sensors::data::GNSSData>>> gnss_queues;

        for (int i = 0; i < NUM_IMU; ++i)
        {
            imus.emplace_back(i + 1, imu_faults[i], imuQueues[i]);
            imu_queues.push_back(std::ref(imuQueues[i]));
        }

        for (int i = 0; i < NUM_GNSS; ++i)
        {
            gnsses.emplace_back(i + 1, gnss_faults[i], gnssQueues[i]);
            gnss_queues.push_back(std::ref(gnssQueues[i]));
        }

        // Create processor and FDIR system
        processData::DataProcessor processor(imu_queues, gnss_queues, processedQueue);
        fdir::FDIR fdir_system(processedQueue, imu_queues, gnss_queues, alarmQueue);

        // Start all components
        startAllSensors(imus, gnsses, processor, fdir_system);

        // Monitor alarms during simulation
        auto alarm_monitor = startAlarmMonitor(alarmQueue, fdir_system, SLEEP_DURATION_S);

        // Run simulation
        std::this_thread::sleep_for(std::chrono::seconds(SLEEP_DURATION_S));

        // Print final status
        printFinalStatus(fdir_system, scenario_name);

        // Stop all components
        stopAllSensors(imus, gnsses, processor, fdir_system);

        // Wait for alarm monitor to finish
        alarm_monitor.join();
    }

    // Function to run the simulation with nominal conditions
    void SimulationController::run_nominal()
    {
        auto always_ok = [](double)
        { return true; };
        std::vector<FaultFn> imu_faults(NUM_IMU, always_ok);
        std::vector<FaultFn> gnss_faults(NUM_GNSS, always_ok);

        runSimulation("nominal", imu_faults, gnss_faults);
    }

    // Function to run the simulation with IMU dropout
    void SimulationController::run_imu_dropout()
    {
        auto always_ok = [](double)
        { return true; };
        auto imu1_fault = [](double t)
        { return t < 3.0; }; // IMU1 fails after 3s
        auto imu2_fault = [](double t)
        { return t < 6.0; }; // IMU2 fails after 6s
        auto imu3_fault = [](double t)
        { return t < 9.0; }; // IMU3 fails after 9s
        auto gnss1_fault = [](double t)
        { return (t < 8.5); }; // GNSS1 fails 4.0-4.5s
        std::vector<FaultFn> imu_faults = {imu1_fault, imu2_fault, imu3_fault};
        std::vector<FaultFn> gnss_faults(NUM_GNSS, gnss1_fault);

        runSimulation("IMU dropout", imu_faults, gnss_faults);
    }

    // Function to run the simulation with GNSS dropout
    void SimulationController::run_gnss_dropout()
    {
        auto always_ok = [](double)
        { return true; };
        auto gnss1_fault = [](double t)
        { return (t < 4.0) || (t > 4.5); }; // GNSS1 fails 4.0-4.5s
        auto gnss2_fault = [](double t)
        { return (t < 6.0) || (t > 6.5); }; // GNSS2 fails 6.0-6.5s

        std::vector<FaultFn> imu_faults(NUM_IMU, always_ok);
        std::vector<FaultFn> gnss_faults = {gnss1_fault, gnss2_fault};

        runSimulation("GNSS dropout", imu_faults, gnss_faults);
    }
} // namespace usecase