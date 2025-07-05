#include "sensors/data/sensorData.hpp"
namespace sensors
{
    namespace data
    {
        // Random noise
        std::default_random_engine rng(std::random_device{}());
        std::normal_distribution<double> noise_gen(0.0, 0.01);

        std::string IMUData::toString() const
        {
            std::ostringstream oss;
            oss << "IMUData{id=" << id
                << ", rate=[" << rate[0] << ", " << rate[1] << ", " << rate[2] << "]}";
            return oss.str();
        }
        std::ostream &operator<<(std::ostream &os, const IMUData &data)
        {
            os << data.toString();
            return os;
        }

        std::string GNSSData::toString() const
        {
            std::ostringstream oss;
            oss << "GNSSData{id=" << id
                << ", position=[" << position[0] << ", " << position[1] << ", " << position[2] << "]}";
            return oss.str();
        }
        std::ostream &operator<<(std::ostream &os, const GNSSData &data)
        {
            os << data.toString();
            return os;
        }
    } // namespace data
} // namespace sensors