#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    void GameWorldEngine::RegisterModule(unique_ptr<ServerModule> &&module) {
        if (module == nullptr)
            return;

        const auto name = module->GetModuleName();
        if (modules_.contains(name))
            return;

        modules_[name] = std::move(module);
    }

    ServerModule *GameWorldEngine::GetModule(const string &name) const {
        const auto it = modules_.find(name);
        return it != modules_.end() ? it->second.get() : nullptr;
    }

    void GameWorldEngine::BlockingRun(const int num) {
        // TODO
        DefaultEventLoop::BlockingRun(num);
    }

    void GameWorldEngine::AsyncRun(const int num) {
        // TODO
        DefaultEventLoop::AsyncRun(num);
    }

    void GameWorldEngine::Shutdown() {
        DefaultEventLoop::Shutdown();
    }
}
