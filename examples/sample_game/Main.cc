#include "SampleGame.hh"
#include "panlid2/GameHost.hh"
#include <cstdlib>
#include <exception>
#include <memory>
#include <spdlog/spdlog.h>

int main(int argc, char** argv) {
    try {
        panlid2::GameHost host{{}};
        host.Run(std::make_unique<Stress>(1000, 9));
    } catch (const std::exception& e) {
        spdlog::critical("Fatal exception: {}", e.what());
        spdlog::shutdown();
        return EXIT_FAILURE;
    } catch (...) {
        spdlog::critical("Fatal unknown exception");
        spdlog::shutdown();
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
