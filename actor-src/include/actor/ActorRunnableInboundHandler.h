#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor {

    class ACTOR_API ActorRunnableInboundHandler final : public ActorShellInboundAdapter {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}