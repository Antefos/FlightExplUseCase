#pragma once

#include <thread>
#include <vector>
#include <string>
#include <functional>

// Forward declarations
namespace sensors
{
    class IMUSensor;
    class GNSSSensor;
}

namespace processData
{
    class DataProcessor;
}

namespace fdir
{
    class FDIR;
    class Alarm;

}

namespace scheduler
{
    template <typename T>
    class Scheduler;
}


using FaultFn = std::function<bool(double)>;

namespace usecase
{
    class SimulationController
    {
    public:
        void run_nominal();
        void run_imu_dropout();
        void run_gnss_dropout();

    private:
        // Helper methods for setup/fault injection
        std::thread startAlarmMonitor(
            scheduler::Scheduler<fdir::Alarm> &alarmQueue,
            fdir::FDIR &fdir_system,
            int duration_seconds);

        void startAllSensors(
            std::vector<sensors::IMUSensor> &imus,
            std::vector<sensors::GNSSSensor> &gnsses,
            processData::DataProcessor &processor,
            fdir::FDIR &fdir_system);

        void stopAllSensors(
            std::vector<sensors::IMUSensor> &imus,
            std::vector<sensors::GNSSSensor> &gnsses,
            processData::DataProcessor &processor,
            fdir::FDIR &fdir_system);

        void printFinalStatus(fdir::FDIR &fdir_system, const std::string &scenario_name);

        void runSimulation(
            const std::string &scenario_name,
            const std::vector<FaultFn> &imu_faults,
            const std::vector<FaultFn> &gnss_faults);
    };
}