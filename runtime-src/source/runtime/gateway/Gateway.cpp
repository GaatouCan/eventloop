#include "runtime/gateway/Gateway.h"
#include "runtime/PipelineHandlerFactory.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/gateway/ClientCommonInboundHandler.h"
#include "runtime/gateway/ClientCommonOutboundHandler.h"
#include "runtime/gateway/ClientLoginHandler.h"

#include <actor/GameWorld.h>
#include <actor/PackageCodec.h>
#include <actor/player/BasePlayer.h>
#include <actor/player/PlayerChannel.h>

#include <asio/strand.hpp>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>


namespace uranus::runtime {

    using network::ChannelHandler;
    using actor::PackageCodec;
    using actor::player::PlayerChannel;
    using actor::player::kPlayerIDKey;
    using asio::detached;

    Gateway::Gateway(GameWorld *world)
        : ServerModule(world),
          guard_(asio::make_work_guard(ctx_)),
#ifdef URANUS_SSL
          sslContext_(asio::ssl::context::tlsv13_server),
#endif
          acceptor_(ctx_) {

#ifdef URANUS_SSL
        sslContext_.set_options(
            asio::ssl::context::no_sslv2 |
            asio::ssl::context::no_sslv3 |
            asio::ssl::context::default_workarounds |
            asio::ssl::context::single_dh_use
        );
#endif
    }

    Gateway::~Gateway() {
        this->onTerminate();

        for (auto &val: pool_) {
            if (val.joinable()) {
                val.join();
            }
        }
    }

    void Gateway::onStart() {
        PipelineHandlerFactory::instance().registerPipelineHandler<PackageCodec>("client.codec.package");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientLoginHandler>("client.inbound.login");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientCommonInboundHandler>("client.inbound.common");
        PipelineHandlerFactory::instance().registerPipelineHandler<ClientCommonOutboundHandler>("client.outbound.common");

        const auto *config = GET_MODULE(getWorld(), ConfigManager);
        const auto &cfg = config->getServerConfig();

        const int port = cfg["server"]["network"]["port"].as<int>();
        const int threads = cfg["server"]["network"]["threads"].as<int>();

#ifdef URANUS_SSL
        SPDLOG_INFO("Using certificate chain file: {}", "config/server.crt");
        sslContext_.use_certificate_chain_file("config/server.crt");

        SPDLOG_INFO("Using private key file: {}", "config/server.key");
        sslContext_.use_private_key_file("config/server.key", asio::ssl::context::pem);
#endif

        for (auto i = 0; i < threads; i++) {
            pool_.emplace_back([this](const std::stop_token &token) {
                ctx_.run();
            });
        }

        co_spawn(ctx_, waitForChannel(port), detached);
        SPDLOG_INFO("Server is listening on port: {}", port);
    }

    void Gateway::onTerminate() {
        // bootstrap_.shutdownGracefully();
        if (ctx_.stopped())
            return;

        acceptor_.close();
        guard_.reset();
        ctx_.stop();

        for (auto &th : pool_) {
            th.request_stop();
        }
    }

    pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel> > Gateway::onPlayerLogin(
        const PlayerID pid,
        const shared_ptr<PlayerChannel> &ch
    ) {
        pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel>> result;

        if (!getWorld()->isRunning())
            return result;

        shared_ptr<PlayerChannel> old;

        do {
            std::lock_guard lock{mutex_};

            if (const auto it = channelMap_.find(pid); it != channelMap_.end()) {
                old = it->second;
                channelMap_.insert_or_assign(it, pid, ch);
            } else {
                channelMap_.insert_or_assign(pid, ch);
            }
        } while (false);

        if (old != nullptr) {
            SPDLOG_WARN(
                "Player[{}] login repeated, redirect from[{}] to [{}]",
                pid, old->getRemoteAddress().to_string(), ch->getRemoteAddress().to_string()
            );

            old->setAttr(kChannelRepeatedKey, true);
            old->removeAttr(kPlayerIDKey);

            result.first = old;
        }

        SPDLOG_INFO("Player[{}] login from: {}", pid, ch->getRemoteAddress().to_string());
        ch->setAttr(kPlayerIDKey, pid);

        result.second = ch;
        return result;
    }

    void Gateway::onClientLogout(const shared_ptr<PlayerChannel> &ch) {
        if (!getWorld()->isRunning())
            return;

        if (ch == nullptr)
            return;

        std::lock_guard lock{mutex_};
        const auto pid_op = ch->attr(kPlayerIDKey);
        if (!pid_op.has_value())
            return;

        const auto pid = pid_op.value();
        const auto it = channelMap_.find(pid);
        if (it == channelMap_.end())
            return;

        if (it->second.get() != ch.get())
            return;

        ch->removeAttr(kPlayerIDKey);
        channelMap_.erase(it);
    }

    shared_ptr<PlayerChannel> Gateway::findChannel(const PlayerID pid) const {
        if (!getWorld()->isRunning())
            return nullptr;

        shared_lock lock{mutex_};
        const auto it = channelMap_.find(pid);
        return it != channelMap_.end() ? it->second : nullptr;
    }

    awaitable<void> Gateway::waitForChannel(uint16_t port) {
        const auto *config = GET_MODULE(getWorld(), ConfigManager);
        const auto &cfg = config->getServerConfig();

        try {
            acceptor_.open(asio::ip::tcp::v4());
            acceptor_.bind({asio::ip::tcp::v4(), port});
            acceptor_.listen();

            while (!ctx_.stopped()) {
                asio::ip::tcp::socket socket(asio::make_strand(ctx_));
                auto [ec] = co_await acceptor_.async_accept(socket);

                if (ec && ec != asio::error::operation_aborted) {
                    SPDLOG_ERROR("Tcp acceptor returned error: {}", ec.message());
                    continue;
                }

                if (!socket.is_open()) {
                    continue;
                }

                const auto ch = make_shared<PlayerChannel>(TcpSocket(std::move(socket), sslContext_), this->getWorld());
                if (!ch)
                    continue;

                auto *pipeline = ch->pipeline();
                for (const auto &handler : cfg["client"]["handler"]) {
                    const auto name = handler.as<std::string>();
                    const auto [ptr, del] = PipelineHandlerFactory::instance().create<ChannelHandler<Package>>(name);
                    if (ptr != nullptr) {
                        pipeline->pushBack(name, ptr, [del](ChannelHandler<Package> *h) {
                            std::invoke(del, h);
                        });
                    }
                }

                ch->connect();
            }
        } catch (std::exception &e) {
            SPDLOG_CRITICAL("Tcp acceptor caught exception: {}", e.what());
            exit(-1);
        }
    }
}
