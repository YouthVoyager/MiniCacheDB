#pragma once

#include "minicachedb/config/config.h"

#include <spdlog/common.h>
#include <spdlog/fmt/fmt.h>

#include <string_view>
#include <utility>

namespace minicachedb {

void InitLogging(const LogConfig& config);
void ShutdownLogging();
void FlushLogs();
void LogMessage(spdlog::level::level_enum level, std::string_view message);

inline void LogTrace(std::string_view message) {
    LogMessage(spdlog::level::trace, message);
}

inline void LogDebug(std::string_view message) {
    LogMessage(spdlog::level::debug, message);
}

inline void LogInfo(std::string_view message) {
    LogMessage(spdlog::level::info, message);
}

inline void LogWarn(std::string_view message) {
    LogMessage(spdlog::level::warn, message);
}

inline void LogError(std::string_view message) {
    LogMessage(spdlog::level::err, message);
}

template <typename... Args>
inline void LogTrace(fmt::format_string<Args...> format, Args&&... args) {
    LogMessage(spdlog::level::trace, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
inline void LogDebug(fmt::format_string<Args...> format, Args&&... args) {
    LogMessage(spdlog::level::debug, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
inline void LogInfo(fmt::format_string<Args...> format, Args&&... args) {
    LogMessage(spdlog::level::info, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
inline void LogWarn(fmt::format_string<Args...> format, Args&&... args) {
    LogMessage(spdlog::level::warn, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
inline void LogError(fmt::format_string<Args...> format, Args&&... args) {
    LogMessage(spdlog::level::err, fmt::format(format, std::forward<Args>(args)...));
}

}  // namespace minicachedb
