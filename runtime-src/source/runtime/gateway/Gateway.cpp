#include "runtime/gateway/Gateway.h"

#include <actor/PackageCodec.h>
#include <actor/player/PlayerChannel.h>
#include <network/ChannelHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {

    using actor::PackageCodec;
    using actor::PlayerChannel;

    Gateway::Gateway(GameWorld *world)
        : ServerModule(world) {
    }

    Gateway::~Gateway() {
    }

    void Gateway::OnStart() {
        // FIXME: Read from config
        const int port = 8080;
        const int threads = 4;

#ifdef URANUS_SSL
        SPDLOG_INFO("Using certificate chain file: {}", "config/server.crt");
        SPDLOG_INFO("Using private key file: {}", "config/server.key");

        bootstrap_.UseCertificateChainFile("config/server.crt");
        bootstrap_.UsePrivateKeyFile("config/server.key");
#endif

        bootstrap_.AcceptChannel<PlayerChannel>([](const PlayerChannel &ch) {
            ch.GetPipeline()->PushBack(new PackageCodec());
        }, GetWorld());

        bootstrap_.HandleErrorCode([](const std::error_code ec) {
            spdlog::warn("Server bootstrap error: {}", ec.message());
        });

        bootstrap_.CatchException([](const std::exception &e) {
            spdlog::error("Server bootstrap exception: {}", e.what());
        });

        bootstrap_.Run(port, threads);
        SPDLOG_INFO("Server is listening on port: {}", port);
    }

    void Gateway::OnTerminate() {
        bootstrap_.ShutdownGracefully();
    }
}
