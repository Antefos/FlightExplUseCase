# FlightExplUseCase

A modern C++17 simulation of a simplified spacecraft sensor processing system, featuring real-time multithreading, fault injection, and fault detection (FDIR).

---

## 0. How to Build & Run

1. **Prerequisites**
    - Linux system
    - CMake (≥3.12)
    - GCC or Clang with C++17 support

2. **Build Instructions**
    ```sh
    git clone https://github.com/Antefos/FlightExplUseCase.git
    cd FlightExplUseCase
    mkdir build && cd build
    cmake ..
    make
    ```

3. **Run Simulation**
    - Executable is generated in the `bin` directory.
    - Usage:
      ```sh
      ./bin/FlightExplUseCase [mode]
      ```
      - Modes:
        - `nominal` - All sensors operate normally (default)
        - `imu_dropout` - IMUs drop out one by one
        - `gnss_dropout` - GNSS data halts for 500ms

    - Example:
      ```sh
      ./bin/FlightExplUseCase nominal
      ```

    - Log files (e.g., `nominal_flight_expl.log`) are generated in the project root.

---

## 1. Overview

This simulation models a spacecraft sensor system with the following architecture:

### System Components

- **IMU Sensors**: 3 units, 100Hz (attitude rate)
- **GNSS Sensors**: 2 units, 20Hz (position)
- **Processor**: 50Hz, averages valid IMU readings and uses most recent GNSS
- **FDIR**: Monitors system health, detects data loss/faults, raises alarms

### Features

- Real-time, multi-threaded execution using standard C++ library
- Thread-safe queues for sensor data exchange
- Fault injection for IMU and GNSS sensors
- FDIR logic:
  - Detects missing/faulty data for 3 consecutive intervals
  - Flags when processor output is missing or outdated
- Traceable logging to file

---

## 2. Code Structure

```
include/
  scheduler/        Thread-safe queue for data exchange
  sensors/          Sensor base class, IMU & GNSS sensors, data structures
  logger/           Trace logger with thread safety
  FDIR/             Fault Detection, Isolation, Recovery
  processData/      Processor logic (averaging/filtering)
  usecase/          Simulation controller & cases
src/
  ...               Implementation files
bin/
  ...               Output executable
CMakeLists.txt
README.md
```

---

## 3. Simulation Modes

- **Nominal**: All sensors produce data, system operates normally
- **IMU Dropout**: IMUs fail one by one, FDIR detects and logs faults
- **GNSS Dropout**: GNSS data halts for 500ms, FDIR detects and logs faults

---

## 4. Output & Logs

- All key events, data, faults, and alarms are logged to a file (e.g., `nominal_flight_expl.log`)
- Log includes timestamps, sensor data, processor output, and FDIR alarms# FlightExplUseCase

A modern C++17 simulation of a simplified spacecraft sensor processing system, featuring real-time multithreading, fault injection, and fault detection (FDIR).

---

## 0. How to Build & Run

1. **Prerequisites**
    - Linux system
    - CMake (≥3.12)
    - GCC or Clang with C++17 support

2. **Build Instructions**
    ```sh
    git clone https://github.com/Antefos/FlightExplUseCase.git
    cd FlightExplUseCase
    mkdir build && cd build
    cmake ..
    make
    ```

3. **Run Simulation**
    - Executable is generated in the `bin` directory.
    - Usage:
      ```sh
      ./bin/FlightExplUseCase [mode]
      ```
      - Modes:
        - `nominal` - All sensors operate normally (default)
        - `imu_dropout` - IMUs drop out one by one
        - `gnss_dropout` - GNSS data halts for 500ms

    - Example:
      ```sh
      ./bin/FlightExplUseCase nominal
      ```

    - Log files (e.g., `nominal_flight_expl.log`) are generated in the project root.

---

## 1. Overview

This simulation models a spacecraft sensor system with the following architecture:

### System Components

- **IMU Sensors**: 3 units, 100Hz (attitude rate)
- **GNSS Sensors**: 2 units, 20Hz (position)
- **Processor**: 50Hz, averages valid IMU readings and uses most recent GNSS
- **FDIR**: Monitors system health, detects data loss/faults, raises alarms

### Features

- Real-time, multi-threaded execution using standard C++ library
- Thread-safe queues for sensor data exchange
- Fault injection for IMU and GNSS sensors
- FDIR logic:
  - Detects missing/faulty data for 3 consecutive intervals
  - Flags when processor output is missing or outdated
- Traceable logging to file

---

## 2. Code Structure

```
include/
  scheduler/        Thread-safe queue for data exchange
  sensors/          Sensor base class, IMU & GNSS sensors, data structures
  logger/           Trace logger with thread safety
  FDIR/             Fault Detection, Isolation, Recovery
  processData/      Processor logic (averaging/filtering)
  usecase/          Simulation controller & cases
src/
  ...               Implementation files
bin/
  ...               Output executable
CMakeLists.txt
README.md
```

---

## 3. Simulation Modes

- **Nominal**: All sensors produce data, system operates normally
- **IMU Dropout**: IMUs fail one by one, FDIR detects and logs faults
- **GNSS Dropout**: GNSS data halts for 500ms, FDIR detects and logs faults

---

## 4. Output & Logs

- All key events, data, faults, and alarms are logged to a file (e.g., `nominal_flight_expl.log`)
- Log includes timestamps, sensor data, processor output, and FDIR alarms

---

## 5. Extending

- To change fault injection or add new fault types, modify `usecase/simulationsCases.cpp`
- For additional processor or FDIR logic, see `processData/` and `FDIR/`

---

## 6. Example Log Output

```
2025-07-06 07:39:45 [INFO] Running nominal simulation...
2025-07-06 07:39:45 [DEBUG] IMUSensor: Generated data at IMUData{id=1, rate=[...]}
2025-07-06 07:39:45 [WARN] FDIR: No GNSS data for >1s
...
```

---

## 7. License

MIT License (see LICENSE file)

---

## 5. Extending

- To change fault injection or add new fault types, modify `usecase/simulationsCases.cpp`
- For additional processor or FDIR logic, see `processData/` and `FDIR/`

---

## 6. Example Log Output

```
2025-07-06 07:39:45 [INFO] Running nominal simulation...
2025-07-06 07:39:45 [DEBUG] IMUSensor: Generated data at IMUData{id=1, rate=[...]}
2025-07-06 07:39:45 [WARN] FDIR: No GNSS data for >1s
...
```

---

## 7. License

MIT License (see LICENSE file)