#include "minicachedb/common/logging.h"
#include "minicachedb/config/config.h"

#include <unistd.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

class ScopedTempDir {
public:
    ScopedTempDir() {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("minicachedb-tests-" + std::to_string(static_cast<long long>(timestamp)) + "-" +
                 std::to_string(static_cast<long long>(getpid())));
        std::filesystem::create_directories(path_);
    }

    ~ScopedTempDir() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    [[nodiscard]] const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

void Expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void ExpectThrows(const std::function<void()>& func, const std::string& expected_substring) {
    try {
        func();
    } catch (const std::exception& ex) {
        if (std::string(ex.what()).find(expected_substring) != std::string::npos) {
            return;
        }

        throw std::runtime_error("Expected exception containing '" + expected_substring +
                                 "', got '" + ex.what() + "'.");
    }

    throw std::runtime_error("Expected exception containing '" + expected_substring +
                             "', but no exception was thrown.");
}

void WriteTextFile(const std::filesystem::path& path, const std::string& contents) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path);
    if (!stream) {
        throw std::runtime_error("Failed to open file for writing: " + path.string());
    }

    stream << contents;
}

minicachedb::CliParseResult ParseArgs(std::vector<std::string> args) {
    std::vector<char*> argv;
    argv.reserve(args.size());

    for (auto& arg : args) {
        argv.push_back(arg.data());
    }

    return minicachedb::ParseCommandLine(static_cast<int>(argv.size()), argv.data());
}

void TestDefaultsWithoutConfigFile() {
    minicachedb::BootstrapOptions options;
    options.config_path = "does-not-exist.toml";
    options.config_path_explicit = false;

    const auto config = minicachedb::LoadConfig(options);
    Expect(config.server.bind_host == "127.0.0.1", "default bind host mismatch");
    Expect(config.server.port == 6380, "default port mismatch");
    Expect(config.logging.level == "info", "default log level mismatch");
    Expect(config.logging.console, "default console logging should be enabled");
    Expect(config.storage.data_dir == std::filesystem::path("var"), "default data dir mismatch");
}

void TestConfigFileLoading() {
    ScopedTempDir temp_dir;
    const auto config_path = temp_dir.path() / "minicachedb.toml";
    WriteTextFile(config_path,
                  "[server]\n"
                  "bind_host = \"0.0.0.0\"\n"
                  "port = 6391\n"
                  "\n"
                  "[logging]\n"
                  "level = \"debug\"\n"
                  "console = false\n"
                  "file = \"logs/test.log\"\n"
                  "\n"
                  "[storage]\n"
                  "data_dir = \"data\"\n");

    minicachedb::BootstrapOptions options;
    options.config_path = config_path.string();
    options.config_path_explicit = true;

    const auto config = minicachedb::LoadConfig(options);
    Expect(config.server.bind_host == "0.0.0.0", "config file bind host mismatch");
    Expect(config.server.port == 6391, "config file port mismatch");
    Expect(config.logging.level == "debug", "config file log level mismatch");
    Expect(!config.logging.console, "config file console flag mismatch");
    Expect(config.logging.file == "logs/test.log", "config file log file mismatch");
    Expect(config.storage.data_dir == std::filesystem::path("data"), "config file data dir mismatch");
}

void TestCliOverridesWin() {
    ScopedTempDir temp_dir;
    const auto config_path = temp_dir.path() / "minicachedb.toml";
    WriteTextFile(config_path,
                  "[server]\n"
                  "bind_host = \"127.0.0.1\"\n"
                  "port = 6380\n"
                  "\n"
                  "[logging]\n"
                  "level = \"info\"\n"
                  "console = true\n"
                  "file = \"\"\n"
                  "\n"
                  "[storage]\n"
                  "data_dir = \"var\"\n");

    const auto cli = ParseArgs({"minicachedb",
                                "--config",
                                config_path.string(),
                                "--port",
                                "6390",
                                "--bind=0.0.0.0",
                                "--log-level",
                                "warn",
                                "--log-file",
                                (temp_dir.path() / "logs" / "override.log").string(),
                                "--data-dir",
                                (temp_dir.path() / "data").string()});

    const auto config = minicachedb::LoadConfig(cli.options);
    Expect(config.server.bind_host == "0.0.0.0", "CLI bind override mismatch");
    Expect(config.server.port == 6390, "CLI port override mismatch");
    Expect(config.logging.level == "warn", "CLI log level override mismatch");
    Expect(config.logging.file == (temp_dir.path() / "logs" / "override.log").string(),
           "CLI log file override mismatch");
    Expect(config.storage.data_dir == temp_dir.path() / "data", "CLI data dir override mismatch");
}

void TestInvalidPortAndLogLevelAreRejected() {
    ExpectThrows(
        [] {
            static_cast<void>(ParseArgs({"minicachedb", "--port", "70000"}));
        },
        "--port");

    ScopedTempDir temp_dir;
    const auto invalid_port_path = temp_dir.path() / "invalid-port.toml";
    WriteTextFile(invalid_port_path,
                  "[server]\n"
                  "port = 70000\n"
                  "\n"
                  "[logging]\n"
                  "level = \"info\"\n"
                  "console = true\n"
                  "file = \"\"\n"
                  "\n"
                  "[storage]\n"
                  "data_dir = \"var\"\n");

    minicachedb::BootstrapOptions invalid_port_options;
    invalid_port_options.config_path = invalid_port_path.string();
    invalid_port_options.config_path_explicit = true;
    ExpectThrows([&invalid_port_options] { static_cast<void>(minicachedb::LoadConfig(invalid_port_options)); },
                 "[server].port");

    const auto invalid_level_path = temp_dir.path() / "invalid-level.toml";
    WriteTextFile(invalid_level_path,
                  "[logging]\n"
                  "level = \"verbose\"\n"
                  "console = true\n"
                  "file = \"\"\n");

    minicachedb::BootstrapOptions invalid_level_options;
    invalid_level_options.config_path = invalid_level_path.string();
    invalid_level_options.config_path_explicit = true;
    ExpectThrows([&invalid_level_options] { static_cast<void>(minicachedb::LoadConfig(invalid_level_options)); },
                 "Unsupported log level");
}

void TestExplicitMissingConfigFails() {
    minicachedb::BootstrapOptions options;
    options.config_path = "missing-config.toml";
    options.config_path_explicit = true;

    ExpectThrows([&options] { static_cast<void>(minicachedb::LoadConfig(options)); },
                 "Config file not found");
}

void TestHelpFlagAndLogFileCreation() {
    const auto help = ParseArgs({"minicachedb", "--help"});
    Expect(help.show_help, "help flag should set show_help");

    ScopedTempDir temp_dir;
    const auto log_path = temp_dir.path() / "logs" / "bootstrap.log";

    minicachedb::LogConfig logging_config;
    logging_config.level = "info";
    logging_config.console = false;
    logging_config.file = log_path.string();

    minicachedb::InitLogging(logging_config);
    minicachedb::LogInfo("bootstrap log file smoke test");
    minicachedb::FlushLogs();
    minicachedb::ShutdownLogging();

    Expect(std::filesystem::exists(log_path), "expected log file to be created");
    Expect(std::filesystem::file_size(log_path) > 0, "expected log file to contain data");
}

}  // namespace

int main() {
    try {
        TestDefaultsWithoutConfigFile();
        TestConfigFileLoading();
        TestCliOverridesWin();
        TestInvalidPortAndLogLevelAreRejected();
        TestExplicitMissingConfigFails();
        TestHelpFlagAndLogFileCreation();
    } catch (const std::exception& ex) {
        std::cerr << "test failure: " << ex.what() << '\n';
        return 1;
    }

    std::cout << "all tests passed\n";
    return 0;
}
