#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace minicachedb {

inline constexpr std::string_view kDefaultConfigPath = "conf/minicachedb.toml";

struct ServerConfig {
    std::string bind_host = "127.0.0.1";
    std::uint16_t port = 6380;
};

struct LogConfig {
    std::string level = "info";
    bool console = true;
    std::string file;
};

struct StorageConfig {
    std::filesystem::path data_dir = "var";
};

struct AppConfig {
    ServerConfig server;
    LogConfig logging;
    StorageConfig storage;
};

struct BootstrapOptions {
    std::string config_path = std::string(kDefaultConfigPath);
    bool config_path_explicit = false;
    std::optional<std::string> bind_host;
    std::optional<std::uint16_t> port;
    std::optional<std::string> log_level;
    std::optional<std::string> log_file;
    std::optional<std::filesystem::path> data_dir;
};

struct CliParseResult {
    BootstrapOptions options;
    bool show_help = false;
};

CliParseResult ParseCommandLine(int argc, char** argv);
std::string BuildUsage(std::string_view program_name);
AppConfig LoadConfig(const BootstrapOptions& options);
std::string DescribeConfig(const AppConfig& config);

}  // namespace minicachedb
