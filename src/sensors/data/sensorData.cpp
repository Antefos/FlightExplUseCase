#include "sensors/data/sensorData.hpp"
namespace sensors
{
    namespace data
    {
        // Random noise
        std::default_random_engine rng(std::random_device{}());
        
        std::normal_distribution<double> noise_gen(0.0, 0.05);

        std::string IMUData::toString() const
        {
            std::ostringstream oss;
            oss << "IMUData{id=" << m_id
                << ", rate=[" << m_rate[0] << ", " << m_rate[1] << ", " << m_rate[2] << "]}";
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
            oss << "GNSSData{id=" << m_id
                << ", position=[" << m_position[0] << ", " << m_position[1] << ", " << m_position[2] << "]}";
            return oss.str();
        }
        std::ostream &operator<<(std::ostream &os, const GNSSData &data)
        {
            os << data.toString();
            return os;
        }
    } // namespace data
} // namespace sensors