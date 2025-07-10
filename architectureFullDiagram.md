# Flight Exploration Use Case - Complete UML Class Diagram
Created: 2025-07-10 19:47:56

```mermaid
classDiagram

%% ================ BASE CLASSES ================
namespace core {
    class BaseComponent {
        # m_period : chrono::milliseconds
        # m_running : atomic<bool>
        # m_thread : thread
        + BaseComponent(milliseconds period)
        + ~BaseComponent()
        + start() : void
        + stop() : void
        # run()* : void
    }
}

namespace sensors {
    class BaseSensor {
        # m_id : int
        # m_fault : FaultFn
        + BaseSensor(int id, FaultFn fn)
        + ~BaseSensor()
    }
}

%% ================ DATA STRUCTURES ================
namespace sensors.data {
    class IMUData {
        + m_timestamp : chrono::steady_clock::time_point
        + m_rate[3] : double
        + m_id : int
        + toString() : string
    }

    class GNSSData {
        + m_timestamp : chrono::steady_clock::time_point
        + m_position[3] : double
        + m_id : int
        + toString() : string
    }
}

namespace processsensor {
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
        + toString() : string
    }
}

namespace fdir {
    class Alarm {
        + m_timestamp : chrono::steady_clock::time_point
        + m_type : AlarmType
        + m_message : string
        + m_sensorId : int
        + toString() : string
    }
    
    class AlarmType {
        <<enumeration>>
        PROCESSOR_NO_VALID_OUTPUT
        SENSOR_FAILURE_IMU
        SENSOR_FAILURE_GNSS
    }
}

namespace logger {
    class LogLevel {
        <<enumeration>>
        DBG
        INFO
        WARN
        ERROR
    }
}

%% ================ UTILITY CLASSES ================
namespace taskqueue {
    class TaskQueue~T~ {
        - m_schedQueue : queue<T>
        - m_schedMutex : mutex
        + push(T val) : void
        + pop_all() : vector<T>
    }
}

namespace logger {
    class TraceLogger {
        - m_logFile : static ofstream
        - m_logMutex : static mutex
        - m_currentLogLevel : static LogLevel
        + log(LogLevel level, string message) : static void
        + initLogFile(string filename) : static void
        + closeLogFile() : static void
        + setLogLevel(LogLevel level) : static void
        + isLogLevelEnabled(LogLevel level) : static bool
        - getTimestamp() : static string
        - logLevelToString(LogLevel level) : static string
    }
}

%% ================ SENSOR CLASSES ================
namespace sensors {
    class IMUSensor {
        - m_queueIMU : TaskQueue<IMUData>&
        + IMUSensor(int id, FaultFn fn, TaskQueue<IMUData>& queue)
        + run() : void
    }
    
    class GNSSSensor {
        - m_queueGNSS : TaskQueue<GNSSData>&
        + GNSSSensor(int id, FaultFn fn, TaskQueue<GNSSData>& queue)
        + run() : void
    }
}

%% ================ PROCESSOR CLASSES ================
namespace processsensor {
    class DataSensorProcessor {
        - m_imuQueues : vector<reference_wrapper<TaskQueue<IMUData>>>
        - m_gnssQueues : vector<reference_wrapper<TaskQueue<GNSSData>>>
        - m_outputQueue : TaskQueue<ProcessedData>&
        - m_lastGnssData : optional<GNSSData>
        + DataSensorProcessor(vector<ref>, vector<ref>, TaskQueue<ProcessedData>&)
        + run() : void
        - processIMUData() : array<double,3>
        - processGNSSData() : optional<GNSSData>
    }
}

%% ================ FDIR CLASSES ================
namespace fdir {
    class FDIR {
        - m_processorQueue : TaskQueue<ProcessedData>&
        - m_imuQueues : vector<reference_wrapper<TaskQueue<IMUData>>>
        - m_gnssQueues : vector<reference_wrapper<TaskQueue<GNSSData>>>
        - m_alarmQueue : TaskQueue<Alarm>&
        - m_imuMissCount : map<int,int>
        - m_gnssMissCount : map<int,int>
        - m_processorMissCount : int
        + FDIR(TaskQueue<ProcessedData>&, vector<ref>, vector<ref>, TaskQueue<Alarm>&)
        + ~FDIR()
        + run() : void
        + printSystemStatus() : void
        + getFailedSensorCount() : int
        + isSystemHealthy() : bool
        - checkProcessorHealth() : void
        - checkSensorHealth() : void
        - checkIMUHealth() : void
        - checkGNSSHealth() : void
        - updateSensorStatus(int, bool, map<int,int>&, AlarmType) : void
        - raiseAlarm(AlarmType, string, int) : void
        + static alarmTypeToString(AlarmType) : string
    }
}

%% ================ SIMULATION CONTROLLER ================
namespace usecase {
    class SimulationController {
        + run_nominal() : void
        + run_imu_dropout() : void
        + run_gnss_dropout() : void
        - startAlarmMonitor(TaskQueue<Alarm>&, FDIR&, int) : thread
        - startAllComponents(vector<IMUSensor>&, vector<GNSSSensor>&, DataSensorProcessor&, FDIR&) : void
        - stopAllComponents(vector<IMUSensor>&, vector<GNSSSensor>&, DataSensorProcessor&, FDIR&) : void
        - runSimulation(string, vector<FaultFn>, vector<FaultFn>) : void
    }
}

%% ================ RELATIONSHIPS ================
%% Inheritance
sensors.IMUSensor --|> sensors.BaseSensor : extends
sensors.IMUSensor --|> core.BaseComponent : extends
sensors.GNSSSensor --|> sensors.BaseSensor : extends
sensors.GNSSSensor --|> core.BaseComponent : extends
processsensor.DataSensorProcessor --|> core.BaseComponent : extends
fdir.FDIR --|> core.BaseComponent : extends

%% Composition & Association
sensors.IMUSensor ..> taskqueue.TaskQueue~IMUData~ : uses
sensors.IMUSensor ..> sensors.data.IMUData : produces
sensors.GNSSSensor ..> taskqueue.TaskQueue~GNSSData~ : uses
sensors.GNSSSensor ..> sensors.data.GNSSData : produces

processsensor.DataSensorProcessor ..> taskqueue.TaskQueue~IMUData~ : reads from
processsensor.DataSensorProcessor ..> taskqueue.TaskQueue~GNSSData~ : reads from
processsensor.DataSensorProcessor ..> taskqueue.TaskQueue~ProcessedData~ : writes to
processsensor.DataSensorProcessor ..> sensors.data.IMUData : processes
processsensor.DataSensorProcessor ..> sensors.data.GNSSData : processes
processsensor.DataSensorProcessor ..> processsensor.ProcessedData : produces

fdir.FDIR ..> taskqueue.TaskQueue~ProcessedData~ : reads from
fdir.FDIR ..> taskqueue.TaskQueue~IMUData~ : monitors
fdir.FDIR ..> taskqueue.TaskQueue~GNSSData~ : monitors
fdir.FDIR ..> taskqueue.TaskQueue~Alarm~ : writes to
fdir.FDIR ..> fdir.Alarm : produces

usecase.SimulationController --> sensors.IMUSensor : creates
usecase.SimulationController --> sensors.GNSSSensor : creates
usecase.SimulationController --> processsensor.DataSensorProcessor : creates
usecase.SimulationController --> fdir.FDIR : creates
usecase.SimulationController ..> taskqueue.TaskQueue : configures

%% Logging
sensors.IMUSensor ..> logger.TraceLogger : logs to
sensors.GNSSSensor ..> logger.TraceLogger : logs to
processsensor.DataSensorProcessor ..> logger.TraceLogger : logs to
fdir.FDIR ..> logger.TraceLogger : logs to
usecase.SimulationController ..> logger.TraceLogger : logs to
```