#include "minicachedb/app/app.h"

#include "minicachedb/common/logging.h"
#include "minicachedb/server/server.h"

#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace minicachedb {

namespace {

std::string BuildFilesystemErrorMessage(const std::filesystem::path& path,
                                        std::string_view action,
                                        const std::error_code& error) {
    std::ostringstream stream;
    stream << "Failed to " << action << " '" << path.string() << "': " << error.message();
    return stream.str();
}

}  // namespace

App::App(AppConfig config) : config_(std::move(config)) {}

int App::Run() {
    std::error_code error;
    std::filesystem::create_directories(config_.storage.data_dir, error);
    if (error) {
        throw std::runtime_error(BuildFilesystemErrorMessage(config_.storage.data_dir,
                                                             "create data directory",
                                                             error));
    }

    LogInfo("effective configuration: {}", DescribeConfig(config_));

    Server server(config_.server);
    if (!server.Initialize()) {
        throw std::runtime_error("Server bootstrap initialization failed.");
    }

    LogInfo("bootstrap ready");
    return 0;
}

}  // namespace minicachedb
