#include "minicachedb/app/app.h"
#include "minicachedb/common/logging.h"
#include "minicachedb/config/config.h"

#include <cstdlib>
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    bool logging_initialized = false;

    try {
        const auto cli = minicachedb::ParseCommandLine(argc, argv);
        if (cli.show_help) {
            std::cout << minicachedb::BuildUsage(argc > 0 ? argv[0] : "minicachedb");
            return EXIT_SUCCESS;
        }

        const auto config = minicachedb::LoadConfig(cli.options);
        minicachedb::InitLogging(config.logging);
        logging_initialized = true;

        minicachedb::LogInfo("MiniCacheDB {} starting up", MINICACHEDB_VERSION);

        minicachedb::App app(config);
        const int exit_code = app.Run();

        minicachedb::ShutdownLogging();
        return exit_code;
    } catch (const std::exception& ex) {
        if (logging_initialized) {
            minicachedb::LogError("startup failed: {}", ex.what());
            minicachedb::ShutdownLogging();
        } else {
            std::cerr << "error: " << ex.what() << '\n';
        }

        return EXIT_FAILURE;
    }
}
