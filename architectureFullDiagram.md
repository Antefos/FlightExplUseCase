```mermaid
classDiagram

%% ==== Sensors ====
class BaseSensor {
    # m_id : int
    # m_fault : FaultFn
    # m_running : atomic\<bool\>
    # m_thread : thread
    # m_sensorPeriod : chrono::milliseconds
    + start()
    + stop()
    + run()
}
note for BaseSensor "Template: BaseSensor<T>"

class IMUSensor {
    - m_queueIMU : TaskQueue
    + IMUSensor()
    + run()
}
class GNSSSensor {
    - m_queueGNSS : TaskQueue
    + GNSSSensor()
    + run()
}

%% ==== Sensor Data ====
class IMUData {
    + m_timestamp : chrono::steady_clock::time_point
    + m_rate[3] : double
    + m_id : int
    + toString()
}
class GNSSData {
    + m_timestamp : chrono::steady_clock::time_point
    + m_position[3] : double
    + m_id : int
    + toString()
}

%% ==== TaskQueue ====
class TaskQueue {
    - m_schedQueue : queue
    - m_schedMutex : mutex
    + push(val)
    + pop_all() : vector
}
note for TaskQueue "Template: TaskQueue<T>"

%% ==== Processing ====
class ProcessedData {
    + m_timestamp : chrono::steady_clock::time_point
    + m_hasValidImu : bool
    + m_avgRateImu[3] : double
    + m_validImuCount : int
    + m_hasValidGnss : bool
    + m_gnssOutdated : bool
    + m_avgPositionGnss[3] : double
    + m_gnssTimestamp : chrono::steady_clock::time_point
    + m_missingImuData : bool
    + m_missingGnssData : bool
    + toString()
}

class DataSensorProcessor {
    - m_running : atomic\<bool\>
    - m_processorThread : thread
    - m_imuQueues : vector<TaskQueue>
    - m_gnssQueues : vector<TaskQueue>
    - m_outputQueue : TaskQueue
    - m_lastGnssData : optional\<GNSSData\>
    - m_lastImuDataTime : chrono::steady_clock::time_point
    - m_lastGnssDataTime : chrono::steady_clock::time_point
    + start()
    + stop()
    - run()
}

%% ==== FDIR ====
class FDIR {
    - m_running : atomic\<bool\>
    - m_fdirThread : thread
    - m_processorQueue : TaskQueue
    - m_imuQueues : vector<TaskQueue>
    - m_gnssQueues : vector<TaskQueue>
    - m_alarmQueue : TaskQueue
    - m_imuHealth : map\<int, SensorHealthStatus\>
    - m_gnssHealth : map\<int, SensorHealthStatus\>
    - m_lastProcessorOutput : chrono::steady_clock::time_point
    - m_lastCheckTime : chrono::steady_clock::time_point
    + start()
    + stop()
    - run()
    + printSystemStatus()
    + getFailedSensorCount()
    + isSystemHealthy()
}
class Alarm {
    + m_timestamp : chrono::steady_clock::time_point
    + m_type : AlarmType
    + m_message : string
    + m_sensorId : int
    + toString()
}
class SensorHealthStatus {
    + m_sensorId : int
    + m_lastDataTime : chrono::steady_clock::time_point
    + m_consecutiveFailures : int
    + m_isFailed : bool
    + m_failureTime : chrono::steady_clock::time_point
}
class AlarmType
note for AlarmType "enum\nPROCESSOR_NO_OUTPUT\nSENSOR_FAILURE_IMU\nSENSOR_FAILURE_GNSS\nPROCESSOR_INVALID_DATA\nGNSS_DATA_OUTDATED\nSYSTEM_DEGRADED"

%% ==== Logging ====
class TraceLogger {
    - m_logFile : static ofstream
    - m_logMutex : static mutex
    - m_currentLogLevel : static LogLevel
    + log(level, msg)
    + initLogFile(filename)
    + closeLogFile()
    + setLogLevel(level)
    + isLogLevelEnabled(level)
}
class LogLevel
note for LogLevel "enum\nTRACE\nDBG\nINFO\nWARN\nERROR"

%% ==== Simulation ====
class SimulationController {
    + run_nominal()
    + run_imu_dropout()
    + run_gnss_dropout()
}

%% ==== Relationships ====
IMUSensor --|> BaseSensor
GNSSSensor --|> BaseSensor
IMUSensor --> TaskQueue
GNSSSensor --> TaskQueue
IMUSensor ..> IMUData
GNSSSensor ..> GNSSData

DataSensorProcessor --> TaskQueue
DataSensorProcessor ..> ProcessedData

FDIR --> TaskQueue
FDIR ..> Alarm
FDIR ..> SensorHealthStatus

SimulationController ..> IMUSensor
SimulationController ..> GNSSSensor
SimulationController ..> DataSensorProcessor
SimulationController ..> FDIR
```