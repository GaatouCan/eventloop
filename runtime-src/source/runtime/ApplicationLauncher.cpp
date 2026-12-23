#include "runtime/ApplicationLauncher.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/PipelineHandlerFactory.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/gateway/ClientCommonInboundHandler.h"
#include "runtime/gateway/ClientCommonOutboundHandler.h"
#include "runtime/gateway/ClientLoginHandler.h"
#include "runtime/player/PlayerCommonOutboundHandler.h"
#include "runtime/player/PlayerPackageInboundHandler.h"
#include "runtime/player/PlayerRebindInboundHandler.h"
#include "runtime/service/SerivcePackageInboundHandler.h"
#include "runtime/service/ServiceCommonOutboundHandler.h"

#include <actor/ActorRunnableInboundHandler.h>
#include <actor/PackageCodec.h>
#include <actor/async/ActorAsyncInboundHandler.h>

#include <csignal>
#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <yaml-cpp/yaml.h>


ABSL_FLAG(std::string, config, uranus::runtime::kServerConfigFile, "服务器配置文件路径");

namespace uranus::runtime {

    using actor::PackageCodec;
    using actor::ActorRunnableInboundHandler;
    using actor::async::ActorAsyncInboundHandler;

    ApplicationLauncher::ApplicationLauncher() {
        world_ = make_unique<GameWorldEngine>();
    }

    ApplicationLauncher::~ApplicationLauncher() {
    }

    ApplicationLauncher *ApplicationLauncher::instance() {
        static auto *inst = new ApplicationLauncher();
        return inst;
    }

    void ApplicationLauncher::run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) {
        instance()->_run(argc, argv, std::move(cb));
    }

    void ApplicationLauncher::_run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) {
        // 解析命令行参数,必须在回调之前,保证业务代码读取 flag 时已生效
        absl::ParseCommandLine(argc, argv);

        PipelineHandlerFactory::instance().registerPipelineHandler<ActorRunnableInboundHandler>("actor.inbound.runnable");
        PipelineHandlerFactory::instance().registerPipelineHandler<ActorAsyncInboundHandler>("actor.inbound.async");

        PipelineHandlerFactory::instance().registerPipelineHandler<PackageCodec>("client.codec.package");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientLoginHandler>("client.inbound.login");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientCommonInboundHandler>("client.inbound.common");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientCommonOutboundHandler>("client.outbound.common");

        PipelineHandlerFactory::instance().registerPipelineHandler<PlayerRebindInboundHandler>("player.inbound.rebind");
        PipelineHandlerFactory::instance().registerPipelineHandler<PlayerPackageInboundHandler>("player.inbound.package");
        PipelineHandlerFactory::instance().registerPipelineHandler<PlayerCommonOutboundHandler>("player.outbound.common");

        PipelineHandlerFactory::instance().registerPipelineHandler<ServicePackageInboundHandler>("service.inbound.package");
        PipelineHandlerFactory::instance().registerPipelineHandler<ServiceCommonOutboundHandler>("service.outbound.common");


        world_->registerModule<ConfigManager>(absl::GetFlag(FLAGS_config));
        std::invoke(cb, world_.get());

        int num = 4;
        if (const auto *config = GET_MODULE(world_, ConfigManager)) {
            const auto &cfg = config->getServerConfig();
            num = cfg["server"]["worker"]["threads"].as<int>();
        }

        world_->onSignal({SIGINT, SIGTERM}, [&]() {
            world_->shutdownGracefully();
        });

        world_->run(num);
        world_.reset();
    }
}
