#pragma once

#include "actor/ActorShellInboundHandler.h"

namespace uranus::actor {
    class ACTOR_API ActorShellInboundAdapter : public ActorShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, std::error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, const exception &e) override;
    };
}
