#pragma once

#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor {

    class ACTOR_API ServiceShellDeluxeHandler : public ServiceShellInboundHandler, public ServiceShellOutboundHandler {

    public:
        ServiceShellDeluxeHandler();
        ~ServiceShellDeluxeHandler() override;
    };
}
