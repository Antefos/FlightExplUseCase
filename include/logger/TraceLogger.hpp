#pragma once
#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

#define TRC_TRACE(msg) logger::TraceLogger::log(logger::LogLevel::TRACE, msg)
#define TRC_DEBUG(msg) logger::TraceLogger::log(logger::LogLevel::DEBUG, msg)
#define TRC_INFO(msg) logger::TraceLogger::log(logger::LogLevel::INFO, msg)
#define TRC_WARN(msg) logger::TraceLogger::log(logger::LogLevel::WARN, msg)
#define TRC_ERROR(msg) logger::TraceLogger::log(logger::LogLevel::ERROR, msg)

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