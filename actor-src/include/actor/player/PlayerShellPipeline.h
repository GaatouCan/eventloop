#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/BasePlayer.h"
#include "actor/player/PlayerShellHandler.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor {

    class PlayerShell;

    class ACTOR_API PlayerShellPipeline : public ActorShellPipeline<BasePlayer, PlayerShellHandler>,
                                          public virtual PlayerShellInboundInvoker,
                                          public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellPipeline();
        ~PlayerShellPipeline() override;
    };
}
