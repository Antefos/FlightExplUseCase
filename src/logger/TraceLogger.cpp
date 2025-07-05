#include "logger/TraceLogger.hpp"
#include <iostream>
#include <filesystem>
namespace logger
{
    std::mutex TraceLogger::logMutex;
    std::ofstream TraceLogger::logFile;

    void TraceLogger::init(const std::string &filename)
    {
        std::lock_guard<std::mutex> lock(logMutex);
        if(std::filesystem::exists(filename))
        {   
            std::filesystem::remove(filename);
        }

        logFile.open(filename, std::ios::app);
        if (!logFile)
        {
            std::cerr << "Failed to open log file: " << filename << std::endl;
        }
    }

    void TraceLogger::close()
    {
        std::lock_guard<std::mutex> lock(logMutex);
        if (logFile.is_open())
            logFile.close();
    }

    void TraceLogger::log(LogLevel level, const std::string &message)
    {
        // tocancel: If you forget the lock, your log file or output could become unreadable or even crash your program due to concurrent writes.
        std::lock_guard<std::mutex> lock(logMutex);
        if (logFile.is_open())
        {
            logFile << getTimestamp() << " [" << logLevelToString(level) << "] " << message << std::endl;
        }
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
        case LogLevel::DEBUG:
            return "DEBUG";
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
