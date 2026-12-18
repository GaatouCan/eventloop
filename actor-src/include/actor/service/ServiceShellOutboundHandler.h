#pragma once

#include "actor/ActorShellOutboundHandler.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor::service {

    class ServiceShellHandlerContext;

    /***************************************************************************
     * 服务出站处理器。通过 getOutboundMask() 选择 ServiceShellHandlerMask 的发送事件。
     * 内置路由可向玩家、其他服务或客户端发送普通包。请求和响应只发往玩家或其他服务。
     * 要在内置路由前拦截发送，将处理器排在 service.outbound.common 之后，
     * 转发请求时原样返回 ctx->sendRequest 的结果。
     **************************************************************************/
    class ACTOR_API ServiceShellOutboundHandler : public virtual ServiceShellHandler, public virtual ActorShellOutboundHandler {

    public:
        ServiceShellOutboundHandler();
        ~ServiceShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }
    };
}
