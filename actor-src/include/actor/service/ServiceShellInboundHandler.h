#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::service {

    class ServiceShellHandlerContext;

    class ACTOR_API ServiceShellInboundHandler : public virtual ServiceShellHandler, public virtual ActorShellInboundHandler {

    public:
        ServiceShellInboundHandler();
        ~ServiceShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        virtual void serviceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) = 0;
    };
}
