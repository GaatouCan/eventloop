#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/player/PlayerID.h>
#include <network/ServerBootstrap.h>

#include <mutex>
#include <shared_mutex>
#include <absl/container/flat_hash_map.h>


namespace uranus::actor::player {
    class PlayerChannel;
}

namespace uranus::runtime {

    using actor::ServerModule;
    using actor::GameWorld;
    using actor::player::PlayerID;
    using actor::player::PlayerChannel;
    using common::AttributeKey;
    using network::ServerBootstrap;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using std::make_shared;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::pair;
    using absl::flat_hash_map;


    inline const auto kChannelRepeatedKey = AttributeKey<bool>();
    inline const auto kChannelLogoutKey = AttributeKey<bool>();


    class RUNTIME_API Gateway final : public ServerModule {

    public:
        explicit Gateway(GameWorld *world);
        ~Gateway() override;

        GAMEWORLD_MODULE(Gateway)

        void onStart() override;
        void onTerminate() override;

        pair<shared_ptr<PlayerChannel>, shared_ptr<PlayerChannel>> OnClientLogin(PlayerID pid, const shared_ptr<PlayerChannel> &ch);
        void OnClientLogout(const shared_ptr<PlayerChannel> &ch);

        [[nodiscard]] shared_ptr<PlayerChannel> FindChannel(PlayerID pid) const;

    private:
        ServerBootstrap bootstrap_;

        mutable shared_mutex mtx_;
        flat_hash_map<PlayerID, shared_ptr<PlayerChannel>> channel_map_;
    };
}

