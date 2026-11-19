#pragma once

#include "actor/actor.export.h"

#include "actor/ActorShellHandler.h"
#include "actor/ActorShellInboundInvoker.h"
#include "actor/ActorShellOutboundInvoker.h"

#include <pipeline/PipelineHandlerContext.h>


namespace uranus::actor {

    using pipeline::PipelineHandlerContext;

    class AbstractActorShell;

    class ACTOR_API ActorShellHandlerContext : public virtual PipelineHandlerContext<ActorShellHandler>,
                                               public virtual ActorShellInboundInvoker,
                                               public virtual ActorShellOutboundInvoker {
    public:
        ActorShellHandlerContext();
        ~ActorShellHandlerContext() override;

        [[nodiscard]] virtual AbstractActorShell *shell() const = 0;
    };
}
