# FlightExplUseCase

Simulation of a spacecraft's sensor system with IMU, GNSS, processing, and FDIR components. Sensors provide data at different rates, and the processing component filters and outputs results. The FDIR raises alarms for missing data or sensor failures.
The simulation includes fault injection and generates logfiles for different failure scenarios.

---

## Table of Contents

- [Overview](#overview)
- [System Architecture](#system-architecture)
- [Build Instructions](#build-instructions)
- [Usage](#usage)
- [Simulation Modes](#simulation-modes)
- [Output & Logging](#output--logging)
- [Known Issues: Concurrency & Timing](#known-issues-concurrency--timing)
- [Possible Improvements & Alternative Ideas](#possible-improvements--alternative-ideas)
---

## Overview

FlightExplUseCase simulates a spacecraft's sensor processing with the following key components:

- **3 IMU Sensors** 
- **2 GNSS Sensors** 
- **1 Data Processor** 
- **1 FDIR System**
- **AlarmMonitor** 

---

## System Architecture

### Component Overview
```
┌────────────────────────────────────────────────────────────────┐
│                    FlightExplUseCase                           │
├────────────────────────────────────────────────────────────────┤
│  Sensor Layer                                                  │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌────────┐ ┌────────┐  │
│  │ IMU #1   │ │ IMU #2   │ │ IMU #3   │ │GNSS #1 │ │GNSS #2 │  │
│  │ 100Hz    │ │ 100Hz    │ │ 100Hz    │ │ 20Hz   │ │ 20Hz   │  │
│  └────┬─────┘ └────┬─────┘ └────┬─────┘ └───┬────┘ └───┬────┘  │
├───────┼────────────┼────────────┼───────────┼──────────┼───────┤
│       │            │            │           │          │       │
│  ┌────▼────────────▼────────────▼───────────▼──────────▼─────┐ │
│  │              Thread-Safe TaskQueue Queues                 │ │
│  └────┬─────────────────────────────────────────────────┬────┘ │
├───────┼─────────────────────────────────────────────────┼──────┤
│  ┌────▼─────────────────────────────────────────────────▼────┐ │
│  │                Data Processor (50Hz)                      │ │
│  │  • Average valid IMU readings                             │ │
│  │  • Use most recent GNSS data                              │ │
│  │  • Flag missing/outdated data                             │ │
│  └────┬──────────────────────────────────────────────────────┘ │
├───────┼────────────────────────────────────────────────────────┤
│  ┌────▼──────────────────────────────────────────────────────┐ │
│  │                   FDIR System (50Hz)                      │ │
│  │  • Monitor sensor health                                  │ │
│  │  • Detect consecutive failures (3+ intervals)             │ │
│  │  • Raise alarms for processed data invalidity             │ │
│  │  • Track overall system health status                     │ │
│  └────┬──────────────────────────────────────────────────────┘ │
├───────┼────────────────────────────────────────────────────────┤
│  ┌────▼──────────────────────────────────────────────────────┐ │
│  │                 AlarmMonitor (50Hz)                       │ │
│  │  • Monitor alarm queue during simulation                  │ │
│  │  • Log alarms with timestamps                             │ │
│  └───────────────────────────────────────────────────────────┘ │
└────────────────────────────────────────────────────────────────┘
```

### Data Flow Architecture
1. **Sensors** generate data at their respective frequencies
2. **Thread-safe Queues** buffer data between components
3. **Data Processor** fuses sensor data and validates freshness
4. **FDIR System** monitors all components for faults
5. **AlarmMonitor** reads alarms from the FDIR alarm queue and logs them
6. **Trace Logger** records all activities to file

---

## Design Philosophy & Choices

### Assumption & "Escamotage"
Since there is only one data processor, it is acceptable to consume data from the queues, and similarly, with just one FDIR component reading processed data, this approach works. However, if multiple readers were to access the same data, consuming items from the queue could lead to errors or data loss. For future applications, a more robust buffering mechanism should be implemented to retain data in memory and support multiple consumers.

As a workaround for this task, after identifying the issue, the solution was to avoid popping the last element from the queue, and instead read it as needed. This ensures the queue is never empty, allowing us to check the timestamp of the latest element to detect missing data.

### Modularity & Scalability

- **Common Component Template**: All periodic components inherit from a `BaseComponent`, standardizing threading, start/stop, and timing logic.
- **BaseSensor Abstraction**: All sensors inherit from a common `BaseSensor`, encapsulating ID and fault injection logic.
- **TaskQueue Per Component**: Each sensor and processor has its own `TaskQueue` for input/output. This ensures independence, and easier scalability.
- **Loose Coupling for Parallelism**: TaskQueues decouple producers and consumers, enabling safe parallel execution without synchronization or shared state.
### Fault Tolerance

- **Fault Injection**: Each sensor can be provided a lambda/functor to simulate failures (e.g. "fail after 3 seconds").
- **FDIR**: The FDIR thread monitors all data queues and the processor output, raising alarms for missing/outdated data, or for sensors failing after several intervals.

---

## Build Instructions

### Prerequisites
- **Operating System**: Linux
- **Compiler**: GCC Clang with at least C++17 support
- **Build System**: CMake 3.12 or higher

### Build Steps
```bash

cd FlightExplUseCase

# Only first time
chmod +x build.sh

# mkdir -p build && cd build && cmake .. && cmake --build .
./build.sh

```

---

## Usage

### Run Simulations
```bash
# Run nominal simulation (default)
./bin/FlightExplUseCase

# Run with specific mode
./bin/FlightExplUseCase [mode]
```

### Command Line Options
| Mode | Description | Duration |
|------|-------------|----------|
| `nominal` | All sensors operational (default) | 10 seconds |
| `imu_dropout` | IMUs fail sequentially ( 3,6,9s) | 10 seconds |
| `gnss_dropout` | GNSS data intermittent (0.5s failure) | 10 seconds |

#### Note:
From VsCode you should be able to run different simulations in debug, they are configured in the .vscode/launch.json file

---

## Output & Logging

### Log File Structure
Log files are generated with naming pattern: `{mode}_flight_expl.log`

### Log Levels
- **DBG**: Sensor data and processing details
- **INFO**: Processed data and major events
- **WARN**: Non-critical issues
- **ERROR**: Critical faults and alarms

---

## Known Issues: Concurrency & Timing

- **Timing Inaccuracy:** The current thread and mutex-based architecture does not always guarantee that each component runs at the exact desired frequency. Under system load, some ticks may be delayed or missed.
- **Lock Contention & System Delay:** High-frequency IMU sensors can monopolize access to shared resources (e.g., mutex-protected queues), causing readers to be in delay. This may result in general system delays, potential false FDIR alarms.

**Note:**  
A more efficient, lock-free or lower-contention concurrency solution should be considered, for example, using lock-free ring buffers or carefully designed wait-free data structures.

---

## Possible Improvements & Alternative Ideas

### Keep data in queues
**Current limitation:**
Data are consumed, and since we cannot guarantee exact task frequency execution, we may raise errors such as "data missing" unnecessarily. A better solution might be to keep the data stored (removing only those that are too old), and verify the timestamp to determine the validity of the data.

### Ring Buffer with Shared Mutex for Data Sharing

**Idea:**  
Instead of each sensor pushing data into a queue (where data is "consumed" and removed by the consumer), each sensor could maintain its own fixed-size circular buffer (ring buffer) containing the most recent N samples. The buffer is always updated with the newest data by the producer (sensor), and consumers (such as the processor or FDIR) simply read the latest available data without removing it.

- **Concurrency:**  
  - The buffer is protected via a `std::shared_mutex`.
  - Sensors (writers) acquire an exclusive lock when writing new data.
  - Consumers (readers) acquire a shared lock when reading data.
  - This allows multiple consumers to read the same data concurrently without interfering with each other, and without risk of data being "lost" due to queue consumption.

- **Advantages:**
No data loss, bounded memory, low latency, and easy support for multiple readers without interfering with the producer.

- **Possible Drawbacks** is **overwrite risk**: if a consumer is too slow, it may miss samples as the buffer wraps around.


---