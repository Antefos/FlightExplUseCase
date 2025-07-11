cmake_minimum_required(VERSION 3.12)

#####################
# Project Settings  #
#####################

set(LOCAL_PROJECT_NAME "FlightExplUseCase")
set(LOCAL_PROJECT_VERSION "1.0.0")
set(LOCAL_PROJECT_DESCRIPTION "FlightExplUseCase - A use case for flight exploration")

project(${LOCAL_PROJECT_NAME}
    VERSION ${LOCAL_PROJECT_VERSION}
    DESCRIPTION "${LOCAL_PROJECT_DESCRIPTION}"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)

#####################
# Directory Paths   #
#####################

set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

#####################
# Source Files      #
#####################

set(SOURCES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/logger/TraceLogger.cpp
    ${SRC_DIR}/sensors/data/sensorData.cpp
    ${SRC_DIR}/sensors/IMUSensor.cpp
    ${SRC_DIR}/sensors/GNSSSensor.cpp
    ${SRC_DIR}/FDIR/FDIR.cpp
    ${SRC_DIR}/FDIR/AlarmMonitor.cpp
    ${SRC_DIR}/processSensor/DataSensorProcessor.cpp
    ${SRC_DIR}/usecase/simulationsCases.cpp
)

#####################
# Build Targets     #
#####################

# Create static library
add_library(${LOCAL_PROJECT_NAME}_lib STATIC ${SOURCES})
target_include_directories(${LOCAL_PROJECT_NAME}_lib PUBLIC ${INCLUDE_DIR})

# Create executable
add_executable(${LOCAL_PROJECT_NAME} ${SRC_DIR}/main.cpp)
target_link_libraries(${LOCAL_PROJECT_NAME} PRIVATE ${LOCAL_PROJECT_NAME}_lib)
target_include_directories(${LOCAL_PROJECT_NAME} PRIVATE ${INCLUDE_DIR})

# Set output directories for binaries and libraries
set_target_properties(${LOCAL_PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(${LOCAL_PROJECT_NAME}_lib PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")