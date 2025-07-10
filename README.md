# FlightExplUseCase

Simulation for spacecraft sensor processing system featuring real-time multithreading, fault injection, and comprehensive fault detection, isolation, and recovery (FDIR) capabilities.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-3.12%2B-green.svg)](https://cmake.org/)
[![Platform](https://img.shields.io/badge/Platform-Linux-orange.svg)](https://www.linux.org/)

---

## 📋 Table of Contents

- [Overview](#overview)
- [System Architecture](#system-architecture)
- [Features](#features)
- [Build Instructions](#build-instructions)
- [Usage](#usage)
- [Simulation Modes](#simulation-modes)
- [Code Structure](#code-structure)
- [Technical Details](#technical-details)
- [Output & Logging](#output--logging)
- [Performance Characteristics](#performance-characteristics)
- [Examples](#examples)
- [Extending the System](#extending-the-system)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## 🎯 Overview

FlightExplUseCase simulates a spacecraft's sensor processing pipeline with the following key components:

- **3 IMU Sensors** operating at 100Hz (attitude rate measurement)
- **2 GNSS Sensors** operating at 20Hz (position measurement)
- **1 Data Processor** at 50Hz (sensor fusion and validation)
- **1 FDIR System** at 50Hz (fault detection and alarm management)

The system demonstrates real-world aerospace software challenges including:
- Real-time data processing under strict timing constraints
- Sensor fault detection and system degradation handling
- Thread-safe inter-component communication
- Comprehensive logging and health monitoring

---

## 🏗️ System Architecture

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
│  │  • Raise alarms for system degradation                    │ │
│  │  • Track overall system health status                     │ │
│  └───────────────────────────────────────────────────────────┘ │
└────────────────────────────────────────────────────────────────┘
```

### Data Flow Architecture
1. **Sensors** generate timestamped data at their respective frequencies
2. **Thread-safe Queues** buffer data between components
3. **Data Processor** fuses sensor data and validates freshness
4. **FDIR System** monitors all components for faults
5. **Trace Logger** records all activities to file

---

## ✨ Features

### Core Capabilities
- ✅ **Real-time Processing**: Precise timing using `std::chrono`
- ✅ **Multithreading**: Each component runs in dedicated threads
- ✅ **Thread Safety**: Mutex-protected queues and atomic operations
- ✅ **Fault Injection**: Configurable sensor failure patterns
- ✅ **FDIR Logic**: Comprehensive fault detection and recovery
- ✅ **Logging**: Structured, thread-safe file logging
- ✅ **Memory Safety**: No raw pointers, automatic resource management

### Advanced Features
- **Sensor Fusion**: IMU data averaging with outlier detection
- **Data Validation**: Timestamp-based freshness checking
- **Health Monitoring**: Real-time system status tracking
- **Alarm Management**: Categorized fault reporting
- **Graceful Degradation**: Continued operation with failed sensors

---

## 🔧 Build Instructions

### Prerequisites
- **Operating System**: Linux (Ubuntu 18.04+ recommended)
- **Compiler**: GCC 7+ or Clang 5+ with C++17 support
- **Build System**: CMake 3.12 or higher
- **Dependencies**: Standard C++ library only (no external dependencies)

### Build Steps
```bash
# Clone the repository
git clone https://github.com/Antefos/FlightExplUseCase.git
cd FlightExplUseCase

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake ..

# Build the project
make -j$(nproc)

# Verify build success
ls ../bin/FlightExplUseCase
```

### Build Options
```bash
# Debug build
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Release build with optimizations
cmake -DCMAKE_BUILD_TYPE=Release ..

# Clean build
make clean
```

---

## 🚀 Usage

### Basic Usage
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
| `imu_dropout` | IMUs fail sequentially | 10 seconds |
| `gnss_dropout` | GNSS data intermittent | 10 seconds |

### Examples
```bash
# Nominal operation - baseline performance
./bin/FlightExplUseCase nominal

# IMU failure scenario - sensors drop out at 3s, 6s, 9s
./bin/FlightExplUseCase imu_dropout

# GNSS failure scenario - brief data outages
./bin/FlightExplUseCase gnss_dropout
```

---

## 🎮 Simulation Modes

### 1. Nominal Mode (`nominal`)
- **Scenario**: All sensors operate normally
- **Purpose**: Baseline system performance validation
- **Expected Output**: Continuous data processing, no alarms
- **Use Case**: System verification and performance benchmarking

### 2. IMU Dropout Mode (`imu_dropout`)
- **Scenario**: IMU sensors fail progressively
  - IMU #1 fails at t=3.0s
  - IMU #2 fails at t=6.0s  
  - IMU #3 fails at t=9.0s
- **Purpose**: Test sensor redundancy and graceful degradation
- **Expected Output**: FDIR alarms, reduced but continued processing

### 3. GNSS Dropout Mode (`gnss_dropout`)
- **Scenario**: GNSS sensors experience brief outages
  - GNSS #1: 0.2s-2.0s outage
  - GNSS #2: 6.0s-6.5s outage
- **Purpose**: Test data staleness detection and recovery
- **Expected Output**: Outdated data warnings, automatic recovery

---

## 📁 Code Structure

```
FlightExplUseCase/
├── include/                    # Header files
│   ├── taskqueue/              # Thread-safe queue implementation
│   │   └── TaskQueue.hpp
│   ├── sensors/                # Sensor framework
│   │   ├── BaseSensor.hpp      # Template base class
│   │   ├── IMUSensor.hpp       # IMU sensor implementation
│   │   ├── GNSSSensor.hpp      # GNSS sensor implementation
│   │   └── data/
│   │       └── sensorData.hpp  # Data structures
│   ├── processsensor/            # Data fusion logic
│   │   └── processsensor.hpp
│   ├── FDIR/                   # Fault detection system
│   │   └── FDIR.hpp
│   ├── logger/                 # Logging framework
│   │   └── TraceLogger.hpp
│   └── usecase/                # Simulation scenarios
│       └── simulationsCases.hpp
├── src/                        # Implementation files
│   ├── main.cpp               # Application entry point
│   ├── taskqueue/
│   ├── sensors/
│   ├── processsensor/
│   ├── FDIR/
│   ├── logger/
│   └── usecase/
├── bin/                        # Generated executable
├── lib/                        # Static libraries
├── tests/                      # Unit tests (Google Test)
├── CMakeLists.txt             # Build configuration
└── README.md                  # This file
```

---

## ⚙️ Technical Details

### Threading Model
- **Sensor Threads**: Independent threads for each sensor with precise timing
- **Processor Thread**: Single thread for data fusion at 50Hz
- **FDIR Thread**: Dedicated monitoring thread at 50Hz
- **Main Thread**: Simulation control and coordination

### Memory Management
- **RAII**: Automatic resource cleanup using destructors
- **Move Semantics**: Efficient data transfer between threads
- **Smart Pointers**: Automatic memory management where appropriate
- **Stack Allocation**: Prefer stack over heap for performance

### Synchronization
- **Mutex Protection**: Thread-safe queue operations
- **Atomic Variables**: Lock-free state management
- **RAII Locks**: Exception-safe locking with `std::lock_guard`

### Performance Optimizations
- **Template Programming**: Zero-cost abstractions
- **Move Semantics**: Avoid unnecessary copying
- **Efficient Containers**: `std::vector` for data collections
- **Minimal Heap Allocation**: Prefer stack allocation

---

## 📊 Output & Logging

### Log File Structure
Log files are generated with naming pattern: `{mode}_flight_expl.log`

### Log Levels
- **TRACE**: Detailed execution flow
- **DEBUG**: Sensor data and processing details
- **INFO**: System status and major events
- **WARN**: Non-critical issues (e.g., outdated data)
- **ERROR**: Critical faults and alarms

### Sample Log Output
```
2025-07-06 15:17:43 [INFO] Running nominal simulation...
2025-07-06 15:17:43 [INFO] DataSensorProcessor: Started processing at 50Hz
2025-07-06 15:17:43 [INFO] FDIR: Started fault detection and isolation system
2025-07-06 15:17:43 [DBG] IMUSensor: Generated data at IMUData{id=1, rate=[1.001, 0.498, 0.002]}
2025-07-06 15:17:43 [DBG] GNSSSensor: Generated data at GNSSData{id=1, position=[3.005, 5.002, 10.001]}
2025-07-06 15:17:43 [DBG] DataSensorProcessor: ProcessedData{IMU_avg=[1.000,0.500,0.001], count=3, GNSS=[3.005,5.002,10.001]}
```

### Alarm Output Format
```
2025-07-06 15:17:46 [ERROR] FDIR ALARM: [SENSOR_FAILURE_IMU]: {type=[1] SENSOR_FAILURE_IMU, sensor_id=1, msg="IMU failed (no data for 3 consecutive intervals)"}
```

---

## 📈 Performance Characteristics

### Timing Requirements
| Component | Frequency | Period | Timeout Threshold |
|-----------|-----------|--------|-------------------|
| IMU Sensors | 100Hz | 10ms | 50ms |
| GNSS Sensors | 20Hz | 50ms | 100ms |
| Data Processor | 50Hz | 20ms | 100ms |
| FDIR System | 50Hz | 20ms | - |

### Fault Detection Parameters
- **Consecutive Failure Threshold**: 3 missed intervals
- **GNSS Staleness Threshold**: 1000ms (1 second)
- **IMU Data Validity**: 50ms maximum age
- **System Health Check**: Every 20ms

### Resource Usage
- **Memory**: Minimal heap allocation, primarily stack-based
- **CPU**: Efficient with predictable timing patterns
- **Threads**: 7 total (3 IMU + 2 GNSS + 1 Processor + 1 FDIR)

---

## 💡 Examples

### Example 1: Adding Custom Fault Pattern
```cpp
// Custom IMU fault function - fail between 2-4 seconds
auto custom_imu_fault = [](double t) { 
    return t < 2.0 || t > 4.0; 
};

// Use in simulation
std::vector<FaultFn> imu_faults = {custom_imu_fault, always_ok, always_ok};
```

### Example 2: Custom Sensor Parameters
```cpp
// Modify sensor noise characteristics in sensorData.cpp
std::normal_distribution<double> custom_noise(0.0, 0.05); // Higher noise
```

### Example 3: Log Level Configuration
```cpp
// Set logging level in main.cpp
logger::TraceLogger::setLogLevel(logger::LogLevel::INFO); // Less verbose
```

---

## 🔧 Extending the System

### Adding New Sensor Types
1. Create new sensor class inheriting from `BaseSensor<DataType>`
2. Define corresponding data structure
3. Implement sensor-specific logic in `run()` method
4. Add to simulation controller

### Custom Fault Scenarios
1. Define fault functions as lambdas
2. Inject into sensor constructors
3. Add new simulation modes to `simulationsCases.cpp`

### Enhanced FDIR Logic
1. Extend `AlarmType` enum in `FDIR.hpp`
2. Add detection logic in FDIR class methods
3. Implement recovery actions as needed

### Visualization Integration
- Log output can be parsed for real-time plotting
- Add JSON output format for web interfaces
- Integrate with plotting libraries (matplotlib, gnuplot)

---

## 🔍 Troubleshooting

### Common Build Issues
**Issue**: CMake version too old
```bash
# Solution: Install newer CMake
sudo apt update && sudo apt install cmake
```

**Issue**: C++17 not supported
```bash
# Solution: Check compiler version
gcc --version  # Should be 7.0+
clang --version  # Should be 5.0+
```

### Runtime Issues
**Issue**: No executable generated
```bash
# Check build directory
ls bin/
# Rebuild if necessary
make clean && make
```

**Issue**: Permission denied
```bash
# Make executable
chmod +x bin/FlightExplUseCase
```

### Performance Issues
**Issue**: High CPU usage
- Ensure running on multi-core system
- Check system load during simulation
- Verify timing constraints are achievable

---

## 🎓 Educational Value

### Learning Objectives
- **Real-time Systems**: Understanding timing constraints and scheduling
- **Multithreading**: Producer-consumer patterns and synchronization
- **Fault Tolerance**: FDIR concepts in safety-critical systems
- **Modern C++**: C++17 features and best practices
- **Software Architecture**: Modular, extensible design patterns

### Use Cases
- **Aerospace Engineering**: Spacecraft systems modeling
- **Embedded Systems**: Real-time software design
- **Software Engineering**: Concurrent programming examples
- **System Reliability**: Fault detection and recovery strategies

---

## 📄 License

MIT License

Copyright (c) 2025 Antefos

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---

## 📞 Contact & Support

- **Author**: Antefos
- **Repository**: https://github.com/Antefos/FlightExplUseCase
- **Issues**: Please report bugs and feature requests via GitHub Issues
- **Last Updated**: 2025-07-06

---

*FlightExplUseCase - Demonstrating modern C++17 real-time systems with fault tolerance*