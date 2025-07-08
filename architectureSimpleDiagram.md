```mermaid
classDiagram

class IMUSensor
class GNSSSensor
class DataProcessor
class FDIR
class SimulationController
class Scheduler
class TraceLogger

%% Dependencies between main modules and data flow
IMUSensor --> Scheduler : pushes IMUData
GNSSSensor --> Scheduler : pushes GNSSData

DataProcessor --> Scheduler : reads IMUData, GNSSData
DataProcessor --> Scheduler : writes ProcessedData

FDIR --> Scheduler : reads ProcessedData, IMUData, GNSSData
FDIR --> Scheduler : writes Alarm

SimulationController ..> IMUSensor : controls
SimulationController ..> GNSSSensor : controls
SimulationController ..> DataProcessor : controls
SimulationController ..> FDIR : controls
SimulationController ..> Scheduler : configures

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

%% Show what is pushed to Scheduler
Scheduler o-- IMUData
Scheduler o-- GNSSData
Scheduler o-- ProcessedData
Scheduler o-- Alarm
```