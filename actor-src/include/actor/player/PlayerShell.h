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
        PlayerShell(DefaultEventLoop<Envelope> *world, const ExecutorID &id);
        ~PlayerShell() override;

        void InitialPlayer(ActorHandle &&actor, const DataAsset *data, const shared_ptr<PlayerChannel> &ch);

    private:
        weak_ptr<PlayerChannel> channel_;
    };
}

