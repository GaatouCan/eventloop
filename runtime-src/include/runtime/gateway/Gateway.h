#pragma once

#include "runtime/runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/player/PlayerID.h>
#include <common/AttributeKey.h>
#include <network/Channel.h>

#include <mutex>
#include <shared_mutex>
#include <thread>
#include <absl/container/flat_hash_map.h>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/ssl/context.hpp>


namespace uranus::actor::player {
    class PlayerChannel;
}

namespace uranus::runtime {

    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using std::make_shared;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::pair;
    using absl::flat_hash_map;
    using asio::awaitable;
    using common::AttributeKey;
    using network::default_token;
    using network::TcpSocket;
    using network::TcpAcceptor;
    using actor::ServerModule;
    using actor::GameWorld;
    using actor::player::PlayerID;
    using actor::player::PlayerChannel;

    inline const auto kChannelRepeatedKey = AttributeKey<bool>();
    inline const auto kChannelLogoutKey = AttributeKey<bool>();


    class RUNTIME_API Gateway final : public ServerModule {

    public:
        explicit Gateway(GameWorld *world);
        ~Gateway() override;

        GAMEWORLD_MODULE(Gateway)

        void onStart() override;
        void onTerminate() override;

        pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel>> onPlayerLogin(PlayerID pid, const shared_ptr<PlayerChannel> &ch);
        void onClientLogout(const shared_ptr<PlayerChannel> &ch);

        [[nodiscard]] shared_ptr<PlayerChannel> findChannel(PlayerID pid) const;

#if defined(_WIN32) || defined(_WIN64)
#ifdef _DEBUG
        shared_ptr<PlayerChannel> createChannel(const PlayerID &pid);
#endif
#else
#ifndef NDEBUG
        shared_ptr<PlayerChannel> createChannel(const PlayerID &pid);
#endif
#endif

    private:
        awaitable<void> waitForChannel(uint16_t port);

    private:
        asio::io_context ctx_;
        asio::executor_work_guard<asio::io_context::executor_type> guard_;
#ifdef URANUS_SSL
        asio::ssl::context sslContext_;
#endif
        TcpAcceptor acceptor_;
        std::vector<std::jthread> pool_;

        mutable shared_mutex mutex_;
        flat_hash_map<PlayerID, shared_ptr<PlayerChannel>> channelMap_;
    };
}
