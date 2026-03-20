#include "minicachedb/server/server.h"

#include "minicachedb/common/logging.h"

namespace minicachedb {

Server::Server(ServerConfig config) : config_(std::move(config)) {}

bool Server::Initialize() {
    LogInfo("server bootstrap placeholder prepared for {}:{}",
            config_.bind_host,
            config_.port);
    return true;
}

int Server::Run() {
    LogWarn("Server::Run() is not implemented in Phase 0.");
    return 0;
}

}  // namespace minicachedb
