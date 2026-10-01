#pragma once

#include "ActorShellHandler.h"
#include "ActorShellInboundInvoker.h"
#include "ActorShellOutboundInvoker.h"
#include "BaseActor.h"

#include <pipeline/Pipeline.h>


namespace uranus::actor {

    using pipeline::Pipeline;

    template<ActorType T, ActorShellHandlerType H>
    class AbstractActorShell;

    template<ActorType T, ActorShellHandlerType H>
    class ActorShellPipeline : public virtual Pipeline<H>,
                               public virtual ActorShellInboundInvoker,
                               public virtual ActorShellOutboundInvoker {
    public:
        [[nodiscard]] virtual AbstractActorShell<T, H> *GetActorShell() const = 0;
    };
}
