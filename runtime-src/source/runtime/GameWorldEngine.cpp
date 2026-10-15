#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    GameWorldEngine::GameWorldEngine() {
    }

    GameWorldEngine::~GameWorldEngine() {
        timer_th_.request_stop();
        if (timer_th_.joinable()) {
            timer_th_.join();
        }

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    void GameWorldEngine::RegisterModule(unique_ptr<ServerModule> &&module) {
        if (module == nullptr)
            return;

        const auto name = module->GetModuleName();
        if (modules_.contains(name))
            return;

        ordered_.emplace_back(module.get());
        modules_[name] = std::move(module);
    }

    ServerModule *GameWorldEngine::GetModule(const string &name) const {
        const auto it = modules_.find(name);
        return it != modules_.end() ? it->second.get() : nullptr;
    }

    void GameWorldEngine::Run(const int num) {
        for (auto *module: ordered_) {
            module->OnStart();
        }
        // TODO
        DefaultGameWorld::Run(num);
    }

    void GameWorldEngine::Start(const int num) {
        // TODO
        for (auto *module: ordered_) {
            module->OnStart();
        }
        DefaultGameWorld::Start(num);
    }

    void GameWorldEngine::ShutdownGracefully() {
        for (auto it = ordered_.crbegin(); it != ordered_.crend(); ++it) {
            (*it)->OnTerminate();
        }
        DefaultGameWorld::ShutdownGracefully();
    }
}
