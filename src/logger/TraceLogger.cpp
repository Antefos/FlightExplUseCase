#include "logger/TraceLogger.hpp"
#include <iostream>
#include <filesystem>

namespace logger
{
    std::mutex TraceLogger::m_logMutex;
    std::ofstream TraceLogger::m_logFile;
    LogLevel TraceLogger::m_currentLogLevel = LogLevel::TRACE; // Default to INFO level

    void TraceLogger::initLogFile(const std::string &filename)
    {
        std::lock_guard<std::mutex> lock(m_logMutex);
        if (std::filesystem::exists(filename))
        {
            std::filesystem::remove(filename);
        }

        m_logFile.open(filename, std::ios::app);
        if (!m_logFile)
        {
            std::cerr << "Failed to open log file: " << filename << std::endl;
        }
    }

    void TraceLogger::closeLogFile()
    {
        std::lock_guard<std::mutex> lock(m_logMutex);
        if (m_logFile.is_open())
        {
            m_logFile.close();
        }
    }

    void TraceLogger::log(LogLevel level, const std::string &message)
    {
        if (!isLogLevelEnabled(level))
        {
            return;
        }

        if (m_logFile.is_open())
        {
            std::lock_guard<std::mutex> lock(m_logMutex);
            m_logFile << getTimestamp() << " [" << logLevelToString(level) << "] " << message << std::endl;
        }
    }

    void TraceLogger::setLogLevel(LogLevel level)
    {
        TRC_INFO("Setting log level to " + logLevelToString(level));
        std::lock_guard<std::mutex> lock(m_logMutex);
        m_currentLogLevel = level;
    }

    bool TraceLogger::isLogLevelEnabled(LogLevel level)
    {
        return static_cast<int>(level) >= static_cast<int>(m_currentLogLevel);
    }

    std::string TraceLogger::getTimestamp()
    {
        auto now_tt = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::tm time_tm;

#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__)
        localtime_s(&time_tm, &now_tt);
#else
        localtime_r(&now_tt, &time_tm);
#endif
        std::ostringstream ss;
        ss << std::put_time(&time_tm, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    std::string TraceLogger::logLevelToString(const LogLevel &level)
    {
        switch (level)
        {
        case LogLevel::TRACE:
            return "TRACE";
        case LogLevel::DBG:
            return "DBG";
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARN:
            return "WARN";
        case LogLevel::ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
        }
    }
} // namespace logger