#include <chrono>

#include "logger/TraceLogger.hpp"
#include "sensors/data/sensorData.hpp"
#include "usecase/simulationsCases.hpp"

int main(int argc, char *argv[])
{
    usecase::SimulationController sim;
    std::string simMode;
    if (argc < 2)
    {
        TRC_INFO("No simMode specified, running nominal simulation by default...");
        logger::TraceLogger::initLogFile("nominal_flight_expl.log");
        sim.run_nominal();
    }
    else
    {
        simMode = argv[1];
        if (simMode == "nominal")
        {
            logger::TraceLogger::initLogFile(simMode + "_flight_expl.log");
            sim.run_nominal();
        }
        else if (simMode == "imu_dropout")
        {
            logger::TraceLogger::initLogFile(simMode + "_flight_expl.log");
            sim.run_imu_dropout();
        }
        else if (simMode == "gnss_dropout")
        {
            logger::TraceLogger::initLogFile(simMode + "_flight_expl.log");
            sim.run_gnss_dropout();
        }
        else
        {
            std::cout << "Unknown simMode: " << simMode << '\n';
        }
    }
    logger::TraceLogger::closeLogFile();

    return 0;
}