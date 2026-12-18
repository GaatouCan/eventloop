#pragma once

#include "actor/ActorShellHandlerContext.h"
#include "actor/service/ServiceShellInboundInvoker.h"
#include "actor/service/ServiceShellOutboundInvoker.h"


namespace uranus::actor::service {

    /***************************************************************************
     * 服务流水线中的处理器上下文。用 getService() 访问业务对象，
     * 用 getServiceShell()->getServiceID() 查询当前实例的 ID。
     * 观察初始化时，用 fireServiceInitial 将启动参数传给下一个处理器。
     **************************************************************************/
    class ACTOR_API ServiceShellHandlerContext : public ActorShellHandlerContext,
                                                 public virtual ServiceShellInboundInvoker,
                                                 public virtual ServiceShellOutboundInvoker {

    public:
        ServiceShellHandlerContext();
        ~ServiceShellHandlerContext() override;
    };
}
