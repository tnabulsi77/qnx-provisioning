#pragma once

#include <string>

enum class LogLevel
{
    INFO,
    WARN,
    ERROR,
    DEBUG
};

void logEvent(
    LogLevel level,
    const std::string& message);

void logEvent(
    const std::string& message);

void logEvent(
    const std::string& component,
    const std::string& status,
    const std::string& message);
