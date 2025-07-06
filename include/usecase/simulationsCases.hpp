#pragma once

namespace usecase
{
    class SimulationController
    {
    public:
        void run_nominal();
        void run_imu_dropout();
        void run_gnss_dropout();

    private:
        // helper methods for setup/fault injection
    };
} // namespace usecase