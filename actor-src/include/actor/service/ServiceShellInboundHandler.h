#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::service {

    class ServiceShellHandlerContext;

    /***************************************************************************
     * 服务入站处理器。在通用 Shell 事件之外，处理服务实例的初始化。
     * 重写 getInboundMask() 选择 ServiceShellHandlerMask 事件。要拦截业务包和请求，
     * 选择 kReceived 并实现 handleEnvelope，未消费的消息通过 ctx 继续转发。
     **************************************************************************/
    class ACTOR_API ServiceShellInboundHandler : public virtual ServiceShellHandler, public virtual ActorShellInboundHandler {

    public:
        ServiceShellInboundHandler();
        ~ServiceShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        // 服务实例和 ID 绑定后、Shell 启动前同步调用。核心服务的 data 为空，
        // 扩展服务可借用 launchService 传入的数据。通过 ctx->fireServiceInitial(data) 继续传递。
        virtual void serviceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) = 0;
    };
}
