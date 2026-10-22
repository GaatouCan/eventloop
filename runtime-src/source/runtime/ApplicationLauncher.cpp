#include "runtime/ApplicationLauncher.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/config/ConfigManager.h"
#include "eventloop/SignalWatcher.h"

#include <signal.h>

namespace uranus::runtime {

    using eventloop::SignalWatcher;

    ApplicationLauncher::ApplicationLauncher() {
        world_ = make_unique<GameWorldEngine>();
    }

    ApplicationLauncher::~ApplicationLauncher() {
    }

    ApplicationLauncher *ApplicationLauncher::Instance() {
        static auto *inst = new ApplicationLauncher();
        return inst;
    }

    void ApplicationLauncher::Run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) {
        Instance()->_Run(argc, argv, std::move(cb));
    }

    void ApplicationLauncher::_Run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) const {
        world_->RegisterModuleT<ConfigManager>();
        std::invoke(cb, world_.get());

        int num = 4;
        if (const auto *config = GET_MODULE(world_, ConfigManager)) {
            const auto &cfg = config->GetServerConfig();
            num = cfg["server"]["worker"]["threads"].as<int>();
        }

        SignalWatcher::Instance()->Listen({SIGINT, SIGTERM}, world_.get(), [](eventloop::BaseEventLoop *loop) {
            loop->ShutdownGracefully();
        });

        SignalWatcher::Instance()->Install();
        world_->Run(num);
    }

}
