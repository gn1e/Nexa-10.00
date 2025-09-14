#pragma once
#include "../framework.h"

FILE* stream = nullptr;
std::mutex logMutex;

void StopFortniteLogs() {
    freopen_s(&stream, "NUL", "w", stdout);
    freopen_s(&stream, "NUL", "w", stderr);
}

void RestoreFortniteLogs() {
    freopen_s(&stream, "CONOUT$", "w", stdout);
    freopen_s(&stream, "CONOUT$", "w", stderr);
}

enum class LogLevel {
    Log,
    Warning,
    Error,
    Fatal
};

inline const char* LogLevelToString(LogLevel level) {
    switch (level) {
    case LogLevel::Warning: return "Warning: ";
    case LogLevel::Error:   return "Error: ";
    case LogLevel::Fatal:   return "Fatal: ";
    default: return "";
    }
}

template<typename... Args>
void UELog(const char* category, LogLevel level, const std::string& format, Args&&... args) {
    RestoreFortniteLogs();

    std::string formatted = std::vformat(format, std::make_format_args(args...));
    std::cout << std::format("{}: {}{}\n", category, LogLevelToString(level), formatted);
    StopFortniteLogs();
}

#define LogStartup     "LogStartup"
#define LogGameMode    "LogGameMode"
#define LogGameplay    "LogGameplay"
#define LogWorld       "LogWorld"
#define LogInit        "LogInit"

#define LogInit        LogStartup
#define LogHooks       LogGameplay
#define LogLevelLoad   LogWorld

#define UE_LOG(Category, Level, Format, ...) \
    UELog(Category, LogLevel::Level, Format, ##__VA_ARGS__)