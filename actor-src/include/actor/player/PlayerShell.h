#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BasePlayer.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor {

    using eventloop::ExecutorID;
    using std::weak_ptr;

    class PlayerChannel;

    class ACTOR_API PlayerShell final : public AbstractActorShell<BasePlayer, PlayerShellHandler> {

    public:
        inline static const auto kPlayerIDKey = AttributeKey<PlayerID>();

        PlayerShell(DefaultEventLoop<Envelope> *world, const ExecutorID &id);
        ~PlayerShell() override;

        void InitialPlayer(const shared_ptr<PlayerChannel> &ch, const PlayerID &pid, ActorHandle &&actor, const DataAsset *data);

        void SetPlayerID(const PlayerID &pid);
        [[nodiscard]] PlayerID GetPlayerID() const;

        void RebindChannel(const shared_ptr<PlayerChannel> &ch);
        [[nodiscard]] shared_ptr<PlayerChannel> GetBoundChannel() const;

    private:
        weak_ptr<PlayerChannel> channel_;
    };
}

