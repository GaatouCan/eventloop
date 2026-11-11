#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/service/ServiceShellInboundInvoker.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor::service {

    class ACTOR_API ServiceShellPipeline : public ActorShellPipeline,
                                           public virtual ServiceShellInboundInvoker,
                                           public virtual ServiceShellOutboundInvoker {

    public:
        ServiceShellPipeline();
        ~ServiceShellPipeline() override;
    };
}
