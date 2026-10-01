#pragma once

#include "ActorShellHandler.h"
#include "ActorShellInboundInvoker.h"
#include "ActorShellOutboundInvoker.h"
#include "BaseActor.h"

#include <pipeline/PipelineHandlerContext.h>


namespace uranus::actor {

    using pipeline::PipelineHandlerContext;

    template<ActorType T, ActorShellHandlerType H>
    class AbstractActorShell;

    template<ActorType T, ActorShellHandlerType H>
    class ACTOR_API ActorShellHandlerContext : public virtual PipelineHandlerContext<H>,
                                               public virtual ActorShellInboundInvoker,
                                               public virtual ActorShellOutboundInvoker {

    public:
        [[nodiscard]] virtual AbstractActorShell<T, H> *GetActorShell() const = 0;
    };
}
