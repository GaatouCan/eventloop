#pragma once

#include "PlayerShellInboundInvoker.h"

#include <actor/ActorShellHandlerContext.h>

namespace uranus::runtime {

    using actor::ActorShellOutboundInvoker;
    using actor::ActorShellHandlerContext;

    class PlayerShell;

    class RUNTIME_API PlayerShellHandlerContext : public ActorShellHandlerContext,
                                                  public virtual PlayerShellInboundInvoker {
    public:
        PlayerShellHandlerContext();
        ~PlayerShellHandlerContext() override;

        [[nodiscard]] virtual PlayerShell *GetPlayerShell() const = 0;
    };
}
