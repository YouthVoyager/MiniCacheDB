#pragma once

#include "minicachedb/config/config.h"

namespace minicachedb {

class App {
public:
    explicit App(AppConfig config);

    int Run();

private:
    AppConfig config_;
};

}  // namespace minicachedb
