#pragma once
#include "data/sensorData.hpp"
#include "BaseSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "scheduler/Scheduler.hpp"

namespace sensors
{

    class IMUSensor : public BaseSensor<data::IMUData>
    {
        scheduler::Scheduler<data::IMUData> &m_queueIMU;

    public:
        IMUSensor(int id, FaultFn fn, scheduler::Scheduler<data::IMUData> &queueIMU);

        void run() override;
    };
} // namespace sensors