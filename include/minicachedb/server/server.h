#pragma once

#include "minicachedb/config/config.h"

namespace minicachedb {

class Server {
public:
    explicit Server(ServerConfig config);

    bool Initialize();
    int Run();

private:
    ServerConfig config_;
};

}  // namespace minicachedb
