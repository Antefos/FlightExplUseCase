#pragma once
#include "data/sensorData.hpp"
#include "BaseComponent.hpp"
#include "BaseSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "taskqueue/TaskQueue.hpp"

using FaultFn = std::function<bool(double)>;

namespace sensors
{
class GNSSSensor : public BaseComponent, public BaseSensor
{
    taskqueue::TaskQueue<data::GNSSData>& m_queueGNSS;

   public:
    GNSSSensor(int id, FaultFn fn, taskqueue::TaskQueue<data::GNSSData>& queueGNSS);

    void run() override;
};
}  // namespace sensors