#pragma once

#include "actor.export.h"

#include "ActorShellHandler.h"
#include "ActorShellInboundInvoker.h"
#include "ActorShellOutboundInvoker.h"

#include <pipeline/Pipeline.h>


namespace uranus::actor {

    using pipeline::Pipeline;

    class AbstractActorShell;

    class ACTOR_API ActorShellPipeline : public virtual Pipeline<ActorShellHandler>,
                                         public virtual ActorShellInboundInvoker,
                                         public virtual ActorShellOutboundInvoker {
    public:
        ActorShellPipeline();
        ~ActorShellPipeline() override;

        [[nodiscard]] virtual AbstractActorShell *GetActorShell() const = 0;
    };
}
