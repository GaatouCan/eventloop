#include "actor/DefaultGameWorld.h"

#include <spdlog/sinks/stdout_color_sinks.h>

namespace uranus::actor {

    DefaultGameWorld::DefaultGameWorld() {

    }

    DefaultGameWorld::~DefaultGameWorld() {
    }

    void DefaultGameWorld::Run(const int num) {
        DefaultEventLoop::Run(num);
    }

    void DefaultGameWorld::Start(const int num) {
        DefaultEventLoop::Start(num);
    }

    void DefaultGameWorld::ShutdownGracefully() {
        DefaultEventLoop::ShutdownGracefully();
    }
}
