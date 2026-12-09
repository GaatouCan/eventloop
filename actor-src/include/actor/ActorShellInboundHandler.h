#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Envelope.h"

#include <exception>
#include <system_error>

namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    class ActorShellHandlerContext;

    class ACTOR_API ActorShellInboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellInboundHandler();
        ~ActorShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        virtual void actorShellActive(ActorShellHandlerContext *ctx) = 0;
        virtual void actorShellInactive(ActorShellHandlerContext *ctx) = 0;

        virtual void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) = 0;
        virtual void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept = 0;
    };
}
