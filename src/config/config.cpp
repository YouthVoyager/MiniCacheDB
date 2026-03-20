#include "minicachedb/config/config.h"

#include <toml++/toml.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace minicachedb {

namespace {

std::string ToLowerAscii(std::string_view input) {
    std::string value(input);
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string MakeFieldName(std::string_view section, std::string_view key) {
    std::ostringstream stream;
    stream << "[" << section << "]." << key;
    return stream.str();
}

std::uint16_t ParsePortNumber(std::string_view value, std::string_view source) {
    const std::string text(value);
    if (text.empty()) {
        throw std::runtime_error(std::string(source) + " must not be empty.");
    }

    std::size_t parsed_length = 0;
    unsigned long parsed_value = 0;

    try {
        parsed_value = std::stoul(text, &parsed_length, 10);
    } catch (const std::exception&) {
        throw std::runtime_error(std::string(source) + " must be a valid integer.");
    }

    if (parsed_length != text.size()) {
        throw std::runtime_error(std::string(source) + " must be a valid integer.");
    }

    if (parsed_value == 0 || parsed_value > std::numeric_limits<std::uint16_t>::max()) {
        throw std::runtime_error(std::string(source) + " must be between 1 and 65535.");
    }

    return static_cast<std::uint16_t>(parsed_value);
}

std::string NormalizeLogLevel(std::string_view level) {
    const std::string normalized = ToLowerAscii(level);
    if (normalized == "trace" || normalized == "debug" || normalized == "info" ||
        normalized == "warn" || normalized == "warning" || normalized == "error" ||
        normalized == "critical" || normalized == "off") {
        return normalized == "warning" ? "warn" : normalized;
    }

    throw std::runtime_error("Unsupported log level: " + std::string(level));
}

std::optional<std::string> ReadString(const toml::table& table,
                                      std::string_view section,
                                      std::string_view key) {
    const auto node = table[section][key];
    if (!node) {
        return std::nullopt;
    }

    if (const auto value = node.value<std::string>()) {
        return *value;
    }

    throw std::runtime_error(MakeFieldName(section, key) + " must be a string.");
}

std::optional<bool> ReadBool(const toml::table& table,
                             std::string_view section,
                             std::string_view key) {
    const auto node = table[section][key];
    if (!node) {
        return std::nullopt;
    }

    if (const auto value = node.value<bool>()) {
        return *value;
    }

    throw std::runtime_error(MakeFieldName(section, key) + " must be a boolean.");
}

std::optional<std::int64_t> ReadInteger(const toml::table& table,
                                        std::string_view section,
                                        std::string_view key) {
    const auto node = table[section][key];
    if (!node) {
        return std::nullopt;
    }

    if (const auto value = node.value<std::int64_t>()) {
        return *value;
    }

    throw std::runtime_error(MakeFieldName(section, key) + " must be an integer.");
}

void ApplyConfigFileOverrides(AppConfig& config, const std::filesystem::path& config_path) {
    toml::table table;

    try {
        table = toml::parse_file(config_path.string());
    } catch (const toml::parse_error& error) {
        std::ostringstream stream;
        stream << "Failed to parse config file '" << config_path.string() << "' at line "
               << error.source().begin.line << ", column " << error.source().begin.column
               << ": " << error.description();
        throw std::runtime_error(stream.str());
    }

    if (const auto bind_host = ReadString(table, "server", "bind_host")) {
        config.server.bind_host = *bind_host;
    }

    if (const auto port = ReadInteger(table, "server", "port")) {
        if (*port <= 0 || *port > std::numeric_limits<std::uint16_t>::max()) {
            throw std::runtime_error(MakeFieldName("server", "port") +
                                     " must be between 1 and 65535.");
        }

        config.server.port = static_cast<std::uint16_t>(*port);
    }

    if (const auto level = ReadString(table, "logging", "level")) {
        config.logging.level = NormalizeLogLevel(*level);
    }

    if (const auto console = ReadBool(table, "logging", "console")) {
        config.logging.console = *console;
    }

    if (const auto file = ReadString(table, "logging", "file")) {
        config.logging.file = *file;
    }

    if (const auto data_dir = ReadString(table, "storage", "data_dir")) {
        config.storage.data_dir = *data_dir;
    }
}

void ApplyCliOverrides(AppConfig& config, const BootstrapOptions& options) {
    if (options.bind_host) {
        config.server.bind_host = *options.bind_host;
    }

    if (options.port) {
        config.server.port = *options.port;
    }

    if (options.log_level) {
        config.logging.level = NormalizeLogLevel(*options.log_level);
    }

    if (options.log_file) {
        config.logging.file = *options.log_file;
    }

    if (options.data_dir) {
        config.storage.data_dir = *options.data_dir;
    }
}

void ValidateConfig(const AppConfig& config) {
    if (config.server.bind_host.empty()) {
        throw std::runtime_error("[server].bind_host must not be empty.");
    }

    if (config.server.port == 0) {
        throw std::runtime_error("[server].port must be between 1 and 65535.");
    }

    if (config.storage.data_dir.empty()) {
        throw std::runtime_error("[storage].data_dir must not be empty.");
    }

    if (!config.logging.console && config.logging.file.empty()) {
        throw std::runtime_error(
            "Logging configuration must enable console output or set logging.file.");
    }

    static_cast<void>(NormalizeLogLevel(config.logging.level));
}

bool StartsWith(std::string_view value, std::string_view prefix) {
    return value.substr(0, prefix.size()) == prefix;
}

std::optional<std::string> ParseInlineValue(std::string_view argument, std::string_view option) {
    std::string prefix(option);
    prefix.push_back('=');

    if (!StartsWith(argument, prefix)) {
        return std::nullopt;
    }

    return std::string(argument.substr(prefix.size()));
}

std::string ConsumeOptionValue(int argc, char** argv, int& index, std::string_view option) {
    if (index + 1 >= argc) {
        throw std::runtime_error("Missing value for option '" + std::string(option) + "'.");
    }

    ++index;
    return argv[index];
}

}  // namespace

CliParseResult ParseCommandLine(int argc, char** argv) {
    CliParseResult result;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "--help" || argument == "-h") {
            result.show_help = true;
            continue;
        }

        if (auto value = ParseInlineValue(argument, "--config")) {
            result.options.config_path = *value;
            result.options.config_path_explicit = true;
            continue;
        }
        if (auto value = ParseInlineValue(argument, "--bind")) {
            result.options.bind_host = *value;
            continue;
        }
        if (auto value = ParseInlineValue(argument, "--port")) {
            result.options.port = ParsePortNumber(*value, "--port");
            continue;
        }
        if (auto value = ParseInlineValue(argument, "--log-level")) {
            result.options.log_level = NormalizeLogLevel(*value);
            continue;
        }
        if (auto value = ParseInlineValue(argument, "--log-file")) {
            result.options.log_file = *value;
            continue;
        }
        if (auto value = ParseInlineValue(argument, "--data-dir")) {
            result.options.data_dir = std::filesystem::path(*value);
            continue;
        }

        if (argument == "--config") {
            result.options.config_path = ConsumeOptionValue(argc, argv, index, "--config");
            result.options.config_path_explicit = true;
            continue;
        }
        if (argument == "--bind") {
            result.options.bind_host = ConsumeOptionValue(argc, argv, index, "--bind");
            continue;
        }
        if (argument == "--port") {
            result.options.port = ParsePortNumber(ConsumeOptionValue(argc, argv, index, "--port"),
                                                  "--port");
            continue;
        }
        if (argument == "--log-level") {
            result.options.log_level =
                NormalizeLogLevel(ConsumeOptionValue(argc, argv, index, "--log-level"));
            continue;
        }
        if (argument == "--log-file") {
            result.options.log_file = ConsumeOptionValue(argc, argv, index, "--log-file");
            continue;
        }
        if (argument == "--data-dir") {
            result.options.data_dir =
                std::filesystem::path(ConsumeOptionValue(argc, argv, index, "--data-dir"));
            continue;
        }

        throw std::runtime_error("Unknown option: " + argument);
    }

    return result;
}

std::string BuildUsage(std::string_view program_name) {
    const std::filesystem::path binary_path(program_name);
    const std::string binary_name =
        binary_path.filename().empty() ? "minicachedb" : binary_path.filename().string();

    std::ostringstream stream;
    stream << "MiniCacheDB " << MINICACHEDB_VERSION << '\n'
           << '\n'
           << "Usage:\n"
           << "  " << binary_name << " [options]\n"
           << '\n'
           << "Options:\n"
           << "  --config PATH       Path to TOML config file (default: " << kDefaultConfigPath
           << ")\n"
           << "  --bind HOST         Override server.bind_host\n"
           << "  --port PORT         Override server.port\n"
           << "  --log-level LEVEL   Override logging.level\n"
           << "  --log-file PATH     Override logging.file\n"
           << "  --data-dir PATH     Override storage.data_dir\n"
           << "  --help              Show this help message\n"
           << '\n'
           << "Precedence:\n"
           << "  built-in defaults < config file < CLI overrides\n";
    return stream.str();
}

AppConfig LoadConfig(const BootstrapOptions& options) {
    AppConfig config;
    const std::filesystem::path config_path(options.config_path);

    if (options.config_path.empty()) {
        throw std::runtime_error("Configuration path must not be empty.");
    }

    std::error_code error;
    const bool config_exists = std::filesystem::exists(config_path, error);
    if (error) {
        throw std::runtime_error("Failed to inspect config path '" + config_path.string() +
                                 "': " + error.message());
    }

    if (config_exists) {
        ApplyConfigFileOverrides(config, config_path);
    } else if (options.config_path_explicit) {
        throw std::runtime_error("Config file not found: " + config_path.string());
    } else {
        std::cerr << "warning: config file '" << config_path.string()
                  << "' not found; falling back to built-in defaults." << '\n';
    }

    ApplyCliOverrides(config, options);
    ValidateConfig(config);
    return config;
}

std::string DescribeConfig(const AppConfig& config) {
    std::ostringstream stream;
    stream << "server=" << config.server.bind_host << ':' << config.server.port
           << ", log_level=" << config.logging.level
           << ", log_console=" << (config.logging.console ? "true" : "false")
           << ", log_file="
           << (config.logging.file.empty() ? "<disabled>" : config.logging.file)
           << ", data_dir=" << config.storage.data_dir.string();
    return stream.str();
}

}  // namespace minicachedb
