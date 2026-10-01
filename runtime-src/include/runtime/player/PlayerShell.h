#pragma once

#include "PlayerShellInboundInvoker.h"
#include "PlayerShellHandler.h"

#include <actor/AbstractActorShell.h>
#include <actor/BasePlayer.h>


namespace uranus::runtime {

    using actor::AbstractActorShell;
    using actor::BasePlayer;
    using eventloop::ExecutorID;

    class PlayerManager;
    class GameWorldEngine;

    class RUNTIME_API PlayerShell final : public AbstractActorShell<BasePlayer, PlayerShellHandler> {

    public:
        PlayerShell(GameWorldEngine *world, const ExecutorID &id);
        ~PlayerShell() override;
    };
}

