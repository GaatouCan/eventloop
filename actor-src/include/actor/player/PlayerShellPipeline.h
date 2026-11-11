#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    class ACTOR_API PlayerShellPipeline : public ActorShellPipeline,
                                          public virtual PlayerShellInboundInvoker,
                                          public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellPipeline();
        ~PlayerShellPipeline() override;
    };
}
