#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    void GameWorldEngine::RegisterModule(unique_ptr<ServerModule> &&module) {
    }

    ServerModule *GameWorldEngine::GetModule(const string &name) const {
    }

    void GameWorldEngine::BlockingRun(int num) {
        DefaultEventLoop::BlockingRun(num);
    }

    void GameWorldEngine::AsyncRun(int num) {
        DefaultEventLoop::AsyncRun(num);
    }

    void GameWorldEngine::Shutdown() {
        DefaultEventLoop::Shutdown();
    }
}
