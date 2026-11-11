#pragma once

#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

namespace uranus::actor::player {

    class ACTOR_API PlayerShellDeluxeHandler : public virtual PlayerShellInboundHandler, public virtual PlayerShellOutboundHandler {

    public:
        PlayerShellDeluxeHandler();
        ~PlayerShellDeluxeHandler() override;
    };
}
