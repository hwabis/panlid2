#include "SampleGame.hh"
#include "panlid2/GameHost.hh"
#include <memory>

int main(int argc, char** argv) {
    GameHost host{{}};
    host.Run(std::make_unique<SampleGame>());
}
