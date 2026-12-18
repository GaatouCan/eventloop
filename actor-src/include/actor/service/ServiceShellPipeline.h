#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/service/ServiceShellInboundInvoker.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor::service {

    /***************************************************************************
     * 每个 ServiceShell 持有一条服务流水线。它将服务启动参数传给初始化处理器，
     * 并按当前服务的处理器配置分派后续信封和出站消息。
     **************************************************************************/
    class ACTOR_API ServiceShellPipeline : public ActorShellPipeline,
                                           public virtual ServiceShellInboundInvoker,
                                           public virtual ServiceShellOutboundInvoker {

    public:
        ServiceShellPipeline();
        ~ServiceShellPipeline() override;
    };
}
