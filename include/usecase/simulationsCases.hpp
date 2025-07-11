#pragma once

#include <vector>
#include <string>
#include <functional>

namespace sensors
{
class IMUSensor;
class GNSSSensor;
}  // namespace sensors

namespace processSensor
{
class DataSensorProcessor;
}

namespace fdir
{
class FDIR;
class Alarm;
class AlarmMonitor;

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
    void startAllComponents(std::vector<sensors::IMUSensor>& imus,
                            std::vector<sensors::GNSSSensor>& gnsses,
                            processSensor::DataSensorProcessor& processSensor,
                            fdir::FDIR& fdirSystem,
                            fdir::AlarmMonitor& alarmFdirMonitor);

    void stopAllComponents(std::vector<sensors::IMUSensor>& imus,
                           std::vector<sensors::GNSSSensor>& gnsses,
                           processSensor::DataSensorProcessor& processSensor,
                           fdir::FDIR& fdirSystem,
                           fdir::AlarmMonitor& alarmFdirMonitor);

    void runSimulation(const std::string& scenario_name, const std::vector<FaultFn>& imu_faults, const std::vector<FaultFn>& gnss_faults);
};
}  // namespace usecase