#include <chrono>

#include "logger/TraceLogger.hpp"
#include "sensors/data/sensorData.hpp"
#include "usecase/simulationsCases.hpp"

int main(int argc, char *argv[])
{
    usecase::SimulationController sim;
    std::string mode{argv[1]};

    logger::TraceLogger::init(mode + "_flight_expl.log");

    if (argc < 2)
    {
        TRC_INFO("No mode specified, running nominal simulation by default...");
        sim.run_nominal();
    }
    else
    {
        if (mode == "nominal")
        {
            TRC_INFO("Running nominal simulation...");
            sim.run_nominal();
        }
        else if (mode == "imu_dropout")
        {
            sim.run_imu_dropout();
        }
        else if (mode == "gnss_dropout")
        {
            sim.run_gnss_dropout();
        }
        else
        {
            std::cout << "Unknown mode: " << mode << '\n';
        }
    }

    logger::TraceLogger::log(logger::LogLevel::INFO, " antefos is a trace message.");
    TRC_DEBUG("Debugging...");
    TRC_INFO("Some information");
    TRC_WARN("Warning: something might be wrong");
    TRC_ERROR("Error occurred!");

    sensors::data::IMUData imu_data{std::chrono::steady_clock::now(), {0.1, 0.2, 0.3}, 1};
    sensors::data::GNSSData gnss_data{std::chrono::steady_clock::now(), {10.0, 20.0, 30.0}, 1};
    std::cout << imu_data << "\n";
    std::cout << gnss_data << "\n";
    // logger.info(imu_data.toString());
    // logger.info(gnss_data.toString());
    logger::TraceLogger::close();

    return 0;
}
