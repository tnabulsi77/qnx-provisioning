#include "common/Logger.h"

#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>

#include <sstream>

namespace
{
const char* toString(LogLevel level)
{
    switch(level)
    {
        case LogLevel::INFO:  return "INFO";
        case LogLevel::WARN:  return "WARN";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::DEBUG: return "DEBUG";
    }

    return "UNKNOWN";
}

std::string timestamp()
{
    auto now = std::chrono::system_clock::now();

    std::time_t t =
        std::chrono::system_clock::to_time_t(now);

    std::tm tm {};
    localtime_r(&t, &tm);

    std::ostringstream oss;

    oss << std::put_time(
        &tm,
        "%Y-%m-%d %H:%M:%S");

    return oss.str();
}
}

void logEvent(
    LogLevel level,
    const std::string& message)
{
    std::cout
        << "["
        << timestamp()
        << "] "
        << "["
        << toString(level)
        << "] "
        << message
        << std::endl;
}

void logEvent(
    const std::string& message)
{
    logEvent(
        LogLevel::INFO,
        message);
}

void logEvent(
    const std::string& component,
    const std::string& status,
    const std::string& message)
{
    std::cout
        << "["
        << timestamp()
        << "] "
        << "["
        << component
        << "] "
        << "["
        << status
        << "] "
        << message
        << std::endl;
}
