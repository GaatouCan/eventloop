#include "actor/DefaultGameWorld.h"

namespace uranus::actor {
    DefaultGameWorld::DefaultGameWorld() {
    }

    DefaultGameWorld::~DefaultGameWorld() {
    }

    void DefaultGameWorld::run(const int num) {
        DefaultEventLoop::run(num);
    }

    void DefaultGameWorld::shutdownGracefully() {
        DefaultEventLoop::shutdownGracefully();
    }
}
