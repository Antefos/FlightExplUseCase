cmake_minimum_required(VERSION 3.12)

#####################
#      Project      #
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
#    Directories    #
#####################

set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(PWD_DIR ${CMAKE_CURRENT_SOURCE_DIR})

#####################
#     Sources       #
#####################

set(HEADERS
    ${INCLUDE_DIR}/scheduler/Scheduler.hpp
    ${INCLUDE_DIR}/logger/TraceLogger.hpp
    ${INCLUDE_DIR}/sensors/data/sensorData.hpp
    ${INCLUDE_DIR}/sensors/BaseSensor.hpp
    ${INCLUDE_DIR}/sensors/IMUSensor.hpp
    ${INCLUDE_DIR}/sensors/GNSSSensor.hpp
    ${INCLUDE_DIR}/FDIR/FDIR.hpp
    ${INCLUDE_DIR}/processData/processData.hpp
    ${INCLUDE_DIR}/usecase/simulationsCases.hpp
)

set(SOURCES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/Scheduler/Scheduler.cpp
    ${SRC_DIR}/logger/TraceLogger.cpp
    ${SRC_DIR}/sensors/data/sensorData.cpp
    ${SRC_DIR}/sensors/BaseSensor.cpp
    ${SRC_DIR}/sensors/IMUSensor.cpp
    ${SRC_DIR}/sensors/GNSSSensor.cpp
    ${SRC_DIR}/FDIR/FDIR.cpp
    ${SRC_DIR}/processData/processData.cpp
    ${SRC_DIR}/usecase/simulationsCases.cpp
)

#####################
#   Build Targets   #
#####################

add_library(${LOCAL_PROJECT_NAME}_lib STATIC ${SOURCES} ${HEADERS})
target_include_directories(${LOCAL_PROJECT_NAME}_lib PUBLIC ${INCLUDE_DIR})

add_executable(${LOCAL_PROJECT_NAME} ${SRC_DIR}/main.cpp)
target_link_libraries(${LOCAL_PROJECT_NAME} PRIVATE ${LOCAL_PROJECT_NAME}_lib)
target_include_directories(${LOCAL_PROJECT_NAME} PRIVATE ${INCLUDE_DIR})

set_target_properties(${LOCAL_PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(${LOCAL_PROJECT_NAME}_lib PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib")

#####################
#   Compilation     #
#####################

set(DEFINES)
set(OPTIONS)

target_compile_definitions(${LOCAL_PROJECT_NAME}_lib PRIVATE ${DEFINES})
target_compile_options(${LOCAL_PROJECT_NAME}_lib PRIVATE ${OPTIONS})

#####################
#   Dependencies    #
#####################

enable_testing()
include(CTest)
add_subdirectory(lib/googletest)
add_subdirectory(tests)
