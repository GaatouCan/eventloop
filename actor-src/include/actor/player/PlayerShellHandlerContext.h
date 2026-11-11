#pragma once

#include "actor/ActorShellHandlerContext.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    class ACTOR_API PlayerShellHandlerContext : public ActorShellHandlerContext,
                                                public virtual PlayerShellInboundInvoker,
                                                public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellHandlerContext();
        ~PlayerShellHandlerContext() override;
    };
}
