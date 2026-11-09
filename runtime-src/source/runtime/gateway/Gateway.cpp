#include "runtime/gateway/Gateway.h"
#include "runtime/gateway/ClientInboundHandler.h"
#include "runtime/gateway/ClientLoginHandler.h"
#include "runtime/gateway/ClientOutboundHandler.h"
#include "runtime/config/ConfigManager.h"

#include <actor/BasePlayer.h>
#include <actor/GameWorld.h>
#include <actor/PackageCodec.h>
#include <actor/player/PlayerChannel.h>
#include <network/ChannelHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {

    using actor::PackageCodec;
    using actor::PlayerChannel;
    using actor::kPlayerIDKey;

    Gateway::Gateway(GameWorld *world)
        : ServerModule(world) {
    }

    Gateway::~Gateway() {
    }

    void Gateway::OnStart() {
        const auto *config = GET_MODULE(GetWorld(), ConfigManager);
        const auto &cfg = config->GetServerConfig();

        const int port = cfg["server"]["network"]["port"].as<int>();
        const int threads = cfg["server"]["network"]["threads"].as<int>();

#ifdef URANUS_SSL
        SPDLOG_INFO("Using certificate chain file: {}", "config/server.crt");
        SPDLOG_INFO("Using private key file: {}", "config/server.key");

        bootstrap_.UseCertificateChainFile("config/server.crt");
        bootstrap_.UsePrivateKeyFile("config/server.key");
#endif

        bootstrap_.AcceptChannel<PlayerChannel>([](const PlayerChannel &ch) {
            ch.GetPipeline()->PushBack("codec", new PackageCodec())
                    .PushBack("login", new ClientLoginHandler())
                    .PushBack("inbound", new ClientInboundHandler())
                    .PushBack("outbound", new ClientOutboundHandler());
        }, GetWorld());

        bootstrap_.HandleErrorCode([](const std::error_code ec) {
            spdlog::warn("Server bootstrap error: {}", ec.message());
        });

        bootstrap_.CatchException([](const std::exception &e) {
            spdlog::error("Server bootstrap exception: {}", e.what());
        });

        bootstrap_.Start(port, threads);
        SPDLOG_INFO("Server is listening on port: {}", port);
    }

    void Gateway::OnTerminate() {
        bootstrap_.ShutdownGracefully();
    }

    pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel> > Gateway::OnClientLogin(
        const PlayerID pid,
        const shared_ptr<PlayerChannel> &ch
    ) {
        pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel> > result;

        if (!GetWorld()->IsRunning())
            return result;

        shared_ptr<PlayerChannel> old;

        do {
            std::lock_guard lock{mtx_};

            if (const auto it = channel_map_.find(pid); it != channel_map_.end()) {
                old = it->second;
                channel_map_.insert_or_assign(it, pid, ch);
            } else {
                channel_map_.insert_or_assign(pid, ch);
            }
        } while (false);

        if (old != nullptr) {
            SPDLOG_WARN("Player[{}] login repeated, redirect from[{}] to [{}]", pid,
                        old->GetRemoteAddress().to_string(), ch->GetRemoteAddress().to_string());

            old->SetAttribute(kChannelRepeatedKey, true);
            old->RemoveAttribute(kPlayerIDKey);

            result.first = old;
        }

        SPDLOG_INFO("Player[{}] login from: {}", pid, ch->GetRemoteAddress().to_string());
        ch->SetAttribute(kPlayerIDKey, pid);

        result.second = ch;
        return result;
    }

    void Gateway::OnClientLogout(const shared_ptr<PlayerChannel> &ch) {
        if (!GetWorld()->IsRunning())
            return;

        if (ch == nullptr)
            return;

        std::lock_guard lock{mtx_};
        const auto pid_op = ch->Attribute(kPlayerIDKey);
        if (!pid_op.has_value())
            return;

        const auto pid = pid_op.value();
        const auto it = channel_map_.find(pid);
        if (it == channel_map_.end())
            return;

        if (it->second.get() != ch.get())
            return;

        ch->RemoveAttribute(kPlayerIDKey);
        channel_map_.erase(it);
    }

    shared_ptr<PlayerChannel> Gateway::FindChannel(const PlayerID pid) const {
        if (!GetWorld()->IsRunning())
            return nullptr;

        shared_lock lock{mtx_};
        const auto it = channel_map_.find(pid);
        return it != channel_map_.end() ? it->second : nullptr;
    }
}
