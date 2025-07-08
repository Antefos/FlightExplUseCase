#pragma once
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>

namespace sensors
{
    namespace data
    {
        extern std::default_random_engine rng;
        extern std::normal_distribution<double> noise_gen;

        struct IMUData
        {
            std::chrono::steady_clock::time_point m_timestamp;
            // Orientation rate on x, y, z axes
            double m_rate[3] = {0.0, 0.0, 0.0};
            int m_id;

            std::string toString() const;
        };

        struct GNSSData
        {
            std::chrono::steady_clock::time_point m_timestamp;
            // Position on x, y, z axes
            double m_position[3] = {0.0, 0.0, 0.0};
            int m_id;

            std::string toString() const;
        };
        std::ostream &operator<<(std::ostream &os, const IMUData &data);
        std::ostream &operator<<(std::ostream &os, const GNSSData &data);
    } // namespace data
} // namespace sensors