#pragma once

#include "actor/ActorShellOutboundHandler.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor::service {

    class ServiceShellHandlerContext;

    class ACTOR_API ServiceShellOutboundHandler : public virtual ServiceShellHandler, public virtual ActorShellOutboundHandler {

    public:
        ServiceShellOutboundHandler();
        ~ServiceShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }
    };
}
