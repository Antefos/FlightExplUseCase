#pragma once
#include "BaseComponent.hpp"
#include "BaseSensor.hpp"
#include "data/sensorData.hpp"
#include "logger/TraceLogger.hpp"
#include "taskqueue/TaskQueue.hpp"

using FaultFn = std::function<bool(double)>;
namespace sensors
{

class IMUSensor : public BaseComponent, public BaseSensor
{
    taskqueue::TaskQueue<data::IMUData>& m_queueIMU;

   public:
    IMUSensor(int id, FaultFn fn, taskqueue::TaskQueue<data::IMUData>& queueIMU);

    void run() override;
};

}  // namespace sensors