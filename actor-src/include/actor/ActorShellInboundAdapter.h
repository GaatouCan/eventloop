#pragma once

#include "actor/ActorShellInboundHandler.h"

namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    class ACTOR_API ActorShellInboundAdapter : public ActorShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;
    };
}
