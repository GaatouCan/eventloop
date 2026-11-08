#include "runtime/ApplicationLauncher.h"
#include "eventloop/SignalWatcher.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/config/ConfigManager.h"

#include <csignal>
#include <absl/flags/flag.h>
#include <absl/flags/parse.h>

ABSL_FLAG(std::string, config, uranus::runtime::kServerConfigFile, "服务器配置文件路径");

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

    void ApplicationLauncher::_Run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) {
        // 解析命令行参数,必须在回调之前,保证业务代码读取 flag 时已生效
        absl::ParseCommandLine(argc, argv);

        world_->RegisterModuleT<ConfigManager>(absl::GetFlag(FLAGS_config));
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
        world_.reset();
    }

}
