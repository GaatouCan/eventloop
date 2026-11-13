#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    GameWorldEngine::GameWorldEngine() {
    }

    GameWorldEngine::~GameWorldEngine() {
        timeoutThread_.request_stop();
        if (timeoutThread_.joinable()) {
            timeoutThread_.join();
        }

        for (auto &th: workers_) {
            if (th.joinable()) {
                th.join();
            }
        }
    }

    void GameWorldEngine::registerModule(unique_ptr<ServerModule> &&module) {
        if (module == nullptr)
            return;

        if (modules_.contains(module->name()))
            return;

        ordered_.emplace_back(module.get());
        modules_.insert_or_assign(module->name(), std::move(module));
    }

    ServerModule *GameWorldEngine::getModule(const std::string &name) const {
        const auto it = modules_.find(name);
        return it != modules_.end() ? it->second.get() : nullptr;
    }

    void GameWorldEngine::run(const int num) {
        for (auto *module : ordered_) {
            module->onStart();
        }
        DefaultGameWorld::run(num);
    }

    void GameWorldEngine::shutdownGracefully() {
        for (auto it = ordered_.crbegin() ; it != ordered_.crend() ; ++it) {
            (*it)->onTerminate();
        }
        DefaultGameWorld::shutdownGracefully();
    }
}
