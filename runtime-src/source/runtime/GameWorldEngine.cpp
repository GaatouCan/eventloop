#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    GameWorldEngine::GameWorldEngine() {
    }

    GameWorldEngine::~GameWorldEngine() {
        JoinWorkers();
    }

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

    void GameWorldEngine::Initial() {
        for (const auto &module: modules_ | std::views::values) {
            module->Initial();
        }
    }

    void GameWorldEngine::BlockingRun(const int num) {
        for (const auto &module: modules_ | std::views::values) {
            module->Start();
        }
        // TODO
        DefaultEventLoop::BlockingRun(num);
    }

    void GameWorldEngine::AsyncRun(const int num) {
        // TODO
        for (const auto &module: modules_ | std::views::values) {
            module->Start();
        }
        DefaultEventLoop::AsyncRun(num);
    }

    void GameWorldEngine::Shutdown() {
        for (const auto &module: modules_ | std::views::values) {
            module->Stop();
        }
        DefaultEventLoop::Shutdown();
    }
}
