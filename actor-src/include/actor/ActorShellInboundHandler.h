#pragma once

#include "actor/ActorShellHandler.h"

namespace uranus::actor {

    class ActorShellHandlerContext;

    class ACTOR_API ActorShellInboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellInboundHandler();
        ~ActorShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnShellActive(ActorShellHandlerContext *) = 0;
    };
}
