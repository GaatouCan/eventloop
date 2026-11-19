#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/ActorShellInboundInvoker.h"
#include "actor/ActorShellOutboundInvoker.h"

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

        [[nodiscard]] virtual AbstractActorShell *shell() const = 0;
    };
}
