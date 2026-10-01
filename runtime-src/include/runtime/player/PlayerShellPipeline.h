#pragma once

#include "PlayerShellHandler.h"
#include "PlayerShellInboundInvoker.h"
#include "PlayerShellOutboundInboker.h"

#include <actor/ActorShellPipeline.h>
#include <actor/BasePlayer.h>


namespace uranus::runtime {
    using actor::ActorShellPipeline;
    using actor::BasePlayer;

    class PlayerShell;

    class RUNTIME_API PlayerShellPipeline : public ActorShellPipeline<BasePlayer, PlayerShellHandler>,
                                            public virtual PlayerShellInboundInvoker,
                                            public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellPipeline();
        ~PlayerShellPipeline() override;
    };
}
