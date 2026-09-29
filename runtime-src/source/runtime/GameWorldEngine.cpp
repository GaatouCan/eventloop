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

    void GameWorldEngine::Run(const int num) {
        for (const auto &module: modules_ | std::views::values) {
            module->Start();
        }
        // TODO
        DefaultEventLoop::Run(num);
    }

    void GameWorldEngine::Start(const int num) {
        // TODO
        for (const auto &module: modules_ | std::views::values) {
            module->Start();
        }
        DefaultEventLoop::Start(num);
    }

    void GameWorldEngine::ShutdownGracefully() {
        for (const auto &module: modules_ | std::views::values) {
            module->Stop();
        }
        DefaultEventLoop::ShutdownGracefully();
    }
}
