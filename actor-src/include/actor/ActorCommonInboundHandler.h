#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor {

    class ACTOR_API ActorCommonInboundHandler final : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}