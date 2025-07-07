#pragma once
#include "data/sensorData.hpp"
#include "BaseSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "scheduler/Scheduler.hpp"

namespace sensors
{
    class GNSSSensor : public BaseSensor<data::GNSSData>
    {
        scheduler::Scheduler<data::GNSSData> &_queueGNSS;

    public:
        GNSSSensor(int id, FaultFn fn, scheduler::Scheduler<data::GNSSData> &queueGNSS);

        void run() override;
    };
} // namespace sensors