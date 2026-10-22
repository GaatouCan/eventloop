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

    void ApplicationLauncher::Run(AnyInvocable<void(GameWorld *)> &&cb) {
        Instance()->_Run(std::move(cb));
    }

    void ApplicationLauncher::_Run(AnyInvocable<void(GameWorld *)> &&cb) const {
        world_->RegisterModuleT<ConfigManager>();
        std::invoke(cb, world_.get());

        SignalWatcher::Instance()->Listen({SIGINT, SIGTERM}, world_.get(), [](eventloop::BaseEventLoop *loop) {
            loop->ShutdownGracefully();
        });

        SignalWatcher::Instance()->Install();
        world_->Run(4);
    }

}
