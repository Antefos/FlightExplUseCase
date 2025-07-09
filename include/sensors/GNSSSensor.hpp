#pragma once
#include "data/sensorData.hpp"
#include "BaseComponent.hpp"
#include "BaseSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "scheduler/Scheduler.hpp"

using FaultFn = std::function<bool(double)>;

namespace sensors
{
class GNSSSensor : public BaseComponent, public BaseSensor
{
    scheduler::Scheduler<data::GNSSData>& m_queueGNSS;

   public:
    GNSSSensor(int id, FaultFn fn, scheduler::Scheduler<data::GNSSData>& queueGNSS);

    void run() override;
};
}  // namespace sensors