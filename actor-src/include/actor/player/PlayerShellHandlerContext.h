#pragma once

#include "actor/ActorShellHandlerContext.h"
#include "actor/BasePlayer.h"
#include "actor/player/PlayerShellHandler.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor {

    class PlayerShell;

    class ACTOR_API PlayerShellHandlerContext : public ActorShellHandlerContext<BasePlayer, PlayerShellHandler>,
                                                public virtual PlayerShellInboundInvoker,
                                                public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellHandlerContext();
        ~PlayerShellHandlerContext() override;
    };
}
