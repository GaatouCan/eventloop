#pragma once

#include "ActorShellHandler.h"
#include "ActorShellInboundInvoker.h"
#include "ActorShellOutboundInvoker.h"

#include <pipeline/Pipeline.h>


namespace uranus::actor {

    using pipeline::Pipeline;

    class AbstractActorShell;

    class ACTOR_API ActorShellHandlerContext : public virtual Pipeline<ActorShellHandler>,
                                               public ActorShellInboundInvoker,
                                               public ActorShellOutboundInvoker {

    public:
        ActorShellHandlerContext();
        ~ActorShellHandlerContext() override;

        [[nodiscard]] virtual AbstractActorShell *GetActorShell() const = 0;
    };
}
