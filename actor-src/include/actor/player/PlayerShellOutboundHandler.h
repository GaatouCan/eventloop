#pragma once

#include "actor/ActorShellOutboundHandler.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor::player {

    using PackageUnique = Package::PackageUnique;

    class PlayerShellHandlerContext;

    class ACTOR_API PlayerShellOutboundHandler : public virtual PlayerShellHandler,
                                                 public virtual ActorShellOutboundHandler {

    public:
        PlayerShellOutboundHandler();
        ~PlayerShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }
    };
}
