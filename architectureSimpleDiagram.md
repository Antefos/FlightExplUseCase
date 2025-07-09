```mermaid
classDiagram

class IMUSensor
class GNSSSensor
class DataProcessor
class FDIR
class SimulationController
class TaskQueue
class TraceLogger

%% Dependencies between main modules and data flow
IMUSensor --> TaskQueue : pushes IMUData
GNSSSensor --> TaskQueue : pushes GNSSData

DataProcessor --> TaskQueue : reads IMUData, GNSSData
DataProcessor --> TaskQueue : writes ProcessedData

FDIR --> TaskQueue : reads ProcessedData, IMUData, GNSSData
FDIR --> TaskQueue : writes Alarm

SimulationController ..> IMUSensor : controls
SimulationController ..> GNSSSensor : controls
SimulationController ..> DataProcessor : controls
SimulationController ..> FDIR : controls
SimulationController ..> TaskQueue : configures

%% TraceLogger usage
IMUSensor ..> TraceLogger : logs events
GNSSSensor ..> TraceLogger : logs events
DataProcessor ..> TraceLogger : logs processing
FDIR ..> TraceLogger : logs alarms/status
SimulationController ..> TraceLogger : logs scenario

%% Data types (optional, simplified)
class IMUData
class GNSSData
class ProcessedData
class Alarm

IMUSensor --|> IMUData
GNSSSensor --|> GNSSData
DataProcessor --|> ProcessedData
FDIR --|> Alarm

%% Show what is pushed to TaskQueue
TaskQueue o-- IMUData
TaskQueue o-- GNSSData
TaskQueue o-- ProcessedData
TaskQueue o-- Alarm
```