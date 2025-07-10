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
}  // namespace sensors

namespace processsensor
{
class DataSensorProcessor;
}

namespace fdir
{
class FDIR;
class Alarm;

}  // namespace fdir

namespace taskqueue
{
template <typename T>
class TaskQueue;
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
    std::thread startAlarmMonitor(taskqueue::TaskQueue<fdir::Alarm>& alarmQueue, fdir::FDIR& fdir_system, int duration_seconds);

    void startAllComponents(std::vector<sensors::IMUSensor>& imus,
                            std::vector<sensors::GNSSSensor>& gnsses,
                            processsensor::DataSensorProcessor& processsensor,
                            fdir::FDIR& fdir_system);

    void stopAllComponents(std::vector<sensors::IMUSensor>& imus,
                           std::vector<sensors::GNSSSensor>& gnsses,
                           processsensor::DataSensorProcessor& processsensor,
                           fdir::FDIR& fdir_system);

    void runSimulation(const std::string& scenario_name, const std::vector<FaultFn>& imu_faults, const std::vector<FaultFn>& gnss_faults);
};
}  // namespace usecase