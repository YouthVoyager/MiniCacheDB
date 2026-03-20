#include "minicachedb/common/logging.h"

#include <spdlog/logger.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace minicachedb {

namespace {

std::string ToLowerAscii(std::string_view input) {
    std::string value(input);
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

spdlog::level::level_enum ParseLogLevel(std::string_view level) {
    const std::string normalized = ToLowerAscii(level);

    if (normalized == "trace") {
        return spdlog::level::trace;
    }
    if (normalized == "debug") {
        return spdlog::level::debug;
    }
    if (normalized == "info") {
        return spdlog::level::info;
    }
    if (normalized == "warn" || normalized == "warning") {
        return spdlog::level::warn;
    }
    if (normalized == "error") {
        return spdlog::level::err;
    }
    if (normalized == "critical") {
        return spdlog::level::critical;
    }
    if (normalized == "off") {
        return spdlog::level::off;
    }

    throw std::runtime_error("Unsupported log level: " + std::string(level));
}

}  // namespace

void InitLogging(const LogConfig& config) {
    const auto level = ParseLogLevel(config.level);

    std::vector<spdlog::sink_ptr> sinks;
    sinks.reserve(2);

    if (config.console) {
        sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    }

    if (!config.file.empty()) {
        const std::filesystem::path log_path(config.file);
        if (log_path.has_parent_path()) {
            std::error_code error;
            std::filesystem::create_directories(log_path.parent_path(), error);
            if (error) {
                std::ostringstream stream;
                stream << "Failed to create log directory '" << log_path.parent_path().string()
                       << "': " << error.message();
                throw std::runtime_error(stream.str());
            }
        }

        sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(config.file, true));
    }

    if (sinks.empty()) {
        throw std::runtime_error("Logging configuration must enable console output or a file sink.");
    }

    auto logger = std::make_shared<spdlog::logger>("minicachedb", sinks.begin(), sinks.end());
    logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    logger->set_level(level);
    logger->flush_on(spdlog::level::info);

    spdlog::set_default_logger(std::move(logger));
    spdlog::set_level(level);
}

void ShutdownLogging() {
    spdlog::shutdown();
}

void FlushLogs() {
    spdlog::apply_all([](const std::shared_ptr<spdlog::logger>& logger) {
        logger->flush();
    });
}

void LogMessage(spdlog::level::level_enum level, std::string_view message) {
    spdlog::log(level, message);
}

}  // namespace minicachedb
