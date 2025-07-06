#include "usecase/simulationsCases.hpp"

#include "sensors/data/sensorData.hpp"
#include "sensors/IMUSensor.hpp"
#include "sensors/GNSSSensor.hpp"
#include "scheduler/Scheduler.hpp"
#include "logger/TraceLogger.hpp"
#include <thread>
#include <mutex>
#include <queue>
#include <vector>
#include <atomic>
#include <chrono>
#include <condition_variable>

namespace usecase
{

    // Function to run the simulation with nominal conditions
    void SimulationController::run_nominal()
    {
        TRC_INFO("Running nominal simulation...");
        // Implement nominal simulation logic here

        std::atomic<bool> running{true};

        // Queues for data passing

        scheduler::Scheduler<sensors::data::IMUData> imu1Queue,imu2Queue,imu3Queue;
        scheduler::Scheduler<sensors::data::GNSSData> gnss1Queue;

        auto always_ok = [](double t)
        { return true; };
        sensors::IMUSensor imu1(1, always_ok, imu1Queue);
        sensors::IMUSensor imu2(2, always_ok, imu2Queue);
        sensors::IMUSensor imu3(3, always_ok, imu3Queue);
        sensors::GNSSSensor gnss1(1, always_ok, gnss1Queue);


        imu1.start();
        imu2.start();
        imu3.start();
        gnss1.start();

        // ... run simulation ...
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        imu1.stop();
        imu2.stop();
        imu3.stop();
        gnss1.stop();
        TRC_INFO("Nominal simulation completed.");
    }

    // Function to run the simulation with IMU dropout
    void SimulationController::run_imu_dropout()
    {
        std::cout << "Running IMU dropout simulation...\n";
        // Implement IMU dropout simulation logic here
    }

    // Function to run the simulation with GNSS dropout
    void SimulationController::run_gnss_dropout()
    {
        std::cout << "Running GNSS dropout simulation...\n";
        // Implement GNSS dropout simulation logic here
    }
} // namespace usecase