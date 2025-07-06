#pragma once
#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

#define TRC_LOG(level, msg) do { \
    std::ostringstream oss; \
    oss << msg; \
    logger::TraceLogger::log(logger::LogLevel::level, oss.str()); \
} while(0)

#define TRC_TRACE(msg) TRC_LOG(TRACE, msg)
#define TRC_DEBUG(msg) TRC_LOG(DEBUG, msg)
#define TRC_INFO(msg)  TRC_LOG(INFO, msg)
#define TRC_WARN(msg)  TRC_LOG(WARN, msg)
#define TRC_ERROR(msg) TRC_LOG(ERROR, msg)

namespace logger
{
    enum class LogLevel
    {
        TRACE,
        DEBUG,
        INFO,
        WARN,
        ERROR
    };

    class TraceLogger
    {
    public:
        static void log(LogLevel level, const std::string &message);
        static void init(const std::string &filename);
        static void close();

    private:
        static std::ofstream logFile;
        static std::mutex logMutex;
        static std::string getTimestamp();
        static std::string logLevelToString(const LogLevel &level);
    };
}