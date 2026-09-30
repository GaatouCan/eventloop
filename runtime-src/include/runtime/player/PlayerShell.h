#pragma once

#include "PlayerShellInboundInvoker.h"

#include <actor/AbstractActorShell.h>

namespace uranus::runtime {

    using actor::AbstractActorShell;
    using eventloop::ExecutorID;

    class PlayerManager;
    class GameWorldEngine;

    class RUNTIME_API PlayerShell final : public AbstractActorShell {

    public:
        PlayerShell(GameWorldEngine *world, const ExecutorID &id);
        ~PlayerShell() override;
    };
}

