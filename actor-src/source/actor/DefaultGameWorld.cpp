#include "actor/DefaultGameWorld.h"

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
