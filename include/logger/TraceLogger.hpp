#pragma once
#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

#define TRC_LOG(level, msg)                                                  \
    do                                                                       \
    {                                                                        \
        if (logger::TraceLogger::isLogLevelEnabled(logger::LogLevel::level)) \
        {                                                                    \
            std::ostringstream oss;                                          \
            oss << msg;                                                      \
            logger::TraceLogger::log(logger::LogLevel::level, oss.str());    \
        }                                                                    \
    } while (0)

#define TRC_TRACE(msg) TRC_LOG(TRACE, msg)
#define TRC_DBG(msg) TRC_LOG(DBG, msg)
#define TRC_INFO(msg) TRC_LOG(INFO, msg)
#define TRC_WARN(msg) TRC_LOG(WARN, msg)
#define TRC_ERROR(msg) TRC_LOG(ERROR, msg)

namespace logger
{
    enum class LogLevel
    {
        TRACE = 0,
        DBG = 1,
        INFO = 2,
        WARN = 3,
        ERROR = 4
    };

    class TraceLogger
    {
    public:
        static void log(LogLevel level, const std::string &message);
        static void initLogFile(const std::string &filename);
        static void closeLogFile();
        static void setLogLevel(LogLevel level);
        static bool isLogLevelEnabled(LogLevel level);

    private:
        static std::ofstream m_logFile;
        static std::mutex m_logMutex;
        static LogLevel m_currentLogLevel;
        static std::string getTimestamp();
        static std::string logLevelToString(const LogLevel &level);
    };
}