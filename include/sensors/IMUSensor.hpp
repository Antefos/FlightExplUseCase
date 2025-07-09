#pragma once
#include "BaseComponent.hpp"
#include "BaseSensor.hpp"
#include "data/sensorData.hpp"
#include "logger/TraceLogger.hpp"
#include "scheduler/Scheduler.hpp"

using FaultFn = std::function<bool(double)>;
namespace sensors
{

class IMUSensor : public BaseComponent, public BaseSensor
{
    scheduler::Scheduler<data::IMUData>& m_queueIMU;

   public:
    IMUSensor(int id, FaultFn fn, scheduler::Scheduler<data::IMUData>& queueIMU);

    void run() override;
};

}  // namespace sensors