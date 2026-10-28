#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {

    class ServiceShellHandlerContext;
    class DataAsset;

    class ACTOR_API ServiceShellInboundHandler : public virtual ServiceShellHandler, public virtual ActorShellInboundHandler {

    public:
        ServiceShellInboundHandler();
        ~ServiceShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) = 0;
    };
}
