#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"
#include "actor/service/ServiceShellInboundInvoker.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor {

    class ServiceShell;

    class ACTOR_API ServiceShellPipeline : public ActorShellPipeline<BaseService, ServiceShellHandler>,
                                           public virtual ServiceShellInboundInvoker,
                                           public virtual ServiceShellOutboundInvoker {

    public:
        ServiceShellPipeline();
        ~ServiceShellPipeline() override;
    };
}
