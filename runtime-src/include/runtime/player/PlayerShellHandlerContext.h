#pragma once

#include "PlayerShellHandler.h"
#include "PlayerShellInboundInvoker.h"
#include "PlayerShellOutboundInboker.h"

#include <actor/ActorShellHandlerContext.h>
#include <actor/BasePlayer.h>


namespace uranus::runtime {

    using actor::BasePlayer;
    using actor::ActorShellHandlerContext;

    class PlayerShell;

    class RUNTIME_API PlayerShellHandlerContext : public ActorShellHandlerContext<BasePlayer, PlayerShellHandler>,
                                                  public virtual PlayerShellInboundInvoker,
                                                  public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellHandlerContext();
        ~PlayerShellHandlerContext() override;
    };
}
