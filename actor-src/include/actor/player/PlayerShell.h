#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BasePlayer.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor {

    using eventloop::ExecutorID;

    class ACTOR_API PlayerShell final : public AbstractActorShell<BasePlayer, PlayerShellHandler> {

    public:
        PlayerShell(DefaultEventLoop<Envelope> *world, const ExecutorID &id);
        ~PlayerShell() override;
    };
}

