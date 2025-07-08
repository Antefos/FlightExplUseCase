#pragma once
#include "data/sensorData.hpp"
#include "BaseSensor.hpp"
#include "logger/TraceLogger.hpp"
#include "scheduler/Scheduler.hpp"
#include "sensorDataBuffer/SensorDataBuffer.hpp"

namespace sensors
{
    class GNSSSensor : public BaseSensor<data::GNSSData>
    {
    private:
        // scheduler::Scheduler<data::GNSSData> &_queueGNSS;
        sensorDataBuffer::SensorDataBuffer<data::GNSSData> m_dataBuffer{10};

    public:
        GNSSSensor(int id, FaultFn fn, sensorDataBuffer::SensorDataBuffer<data::GNSSData> &dataBuffer);

        void run() override;
    };
} // namespace sensors