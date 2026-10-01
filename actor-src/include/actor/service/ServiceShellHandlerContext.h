#pragma once

#include "actor/ActorShellHandlerContext.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"
#include "actor/service/ServiceShellInboundInvoker.h"
#include "actor/service/ServiceShellOutboundInvoker.h"


namespace uranus::actor {

    class ACTOR_API ServiceShellHandlerContext : public ActorShellHandlerContext<BaseService, ServiceShellHandler>,
                                                 public virtual ServiceShellInboundInvoker,
                                                 public virtual ServiceShellOutboundInvoker {

    public:
        ServiceShellHandlerContext();
        ~ServiceShellHandlerContext() override;
    };
}
