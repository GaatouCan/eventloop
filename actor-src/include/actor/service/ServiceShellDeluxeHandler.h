#pragma once

#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor::service {

    class ACTOR_API ServiceShellDeluxeHandler : public virtual ServiceShellInboundHandler, public virtual ServiceShellOutboundHandler {

    public:
        ServiceShellDeluxeHandler();
        ~ServiceShellDeluxeHandler() override;
    };
}
