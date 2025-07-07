#include <chrono>

#include "logger/TraceLogger.hpp"
#include "sensors/data/sensorData.hpp"
#include "usecase/simulationsCases.hpp"

int main(int argc, char *argv[])
{
    usecase::SimulationController sim;
    std::string mode{argv[1]};

    if (argc < 2)
    {
        TRC_INFO("No mode specified, running nominal simulation by default...");
        logger::TraceLogger::initLogFile("nominal_flight_expl.log");
        sim.run_nominal();
    }
    else
    {
        if (mode == "nominal")
        {

            logger::TraceLogger::initLogFile(mode + "_flight_expl.log");
            sim.run_nominal();
        }
        else if (mode == "imu_dropout")
        {
            logger::TraceLogger::initLogFile(mode + "_flight_expl.log");
            sim.run_imu_dropout();
        }
        else if (mode == "gnss_dropout")
        {
            logger::TraceLogger::initLogFile(mode + "_flight_expl.log");
            sim.run_gnss_dropout();
        }
        else
        {
            std::cout << "Unknown mode: " << mode << '\n';
        }
    }
    logger::TraceLogger::closeLogFile();

    return 0;
}
