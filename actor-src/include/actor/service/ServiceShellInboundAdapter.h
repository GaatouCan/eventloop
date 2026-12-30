#pragma once

#include "actor/service/ServiceShellInboundHandler.h"


namespace uranus::actor::service {

    class ACTOR_API ServiceShellInboundAdapter : public ServiceShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void serviceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) override;
        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void handleBeginProcess(ActorShellHandlerContext *ctx) override;
        void handleAfterProcess(ActorShellHandlerContext *ctx) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;
    };
}