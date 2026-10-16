#pragma once

#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

namespace uranus::actor {

    class ACTOR_API PlayerShellDeluxeHandler : public PlayerShellInboundHandler, public PlayerShellOutboundHandler {

    public:
        PlayerShellDeluxeHandler();
        ~PlayerShellDeluxeHandler() override;
    };
}
