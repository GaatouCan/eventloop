#pragma once

#include "ActorShellHandler.h"
#include "ActorShellInboundInvoker.h"
#include "ActorShellOutboundInvoker.h"

#include <pipeline/Pipeline.h>

namespace uranus::actor {

    using pipeline::Pipeline;

    class ActorShell;

    class ACTOR_API ActorShellPipeline : public virtual Pipeline<ActorShellHandler>,
                                         public ActorShellInboundInvoker,
                                         public ActorShellOutboundInvoker {
    public:
        ActorShellPipeline();
        ~ActorShellPipeline() override;

        [[nodiscard]] virtual ActorShell *GetActorShell() const = 0;
    };
}
