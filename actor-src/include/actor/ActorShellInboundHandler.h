#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Envelope.h"

#include <system_error>

namespace uranus::actor {

    using std::exception;

    class ActorShellHandlerContext;

    class ACTOR_API ActorShellInboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellInboundHandler();
        ~ActorShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnShellActive(ActorShellHandlerContext *ctx) = 0;
        virtual void OnShellInactive(ActorShellHandlerContext *ctx) = 0;

        virtual void OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void OnHandleErrorCode(ActorShellHandlerContext *ctx, std::error_code ec);
        virtual void OnExceptionCaught(ActorShellHandlerContext *ctx, const exception &e) = 0;
    };
}
