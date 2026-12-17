#pragma once

#include "actor/ActorShellInboundAdapter.h"


namespace uranus::actor::async {

    class ACTOR_API ActorAsyncInboundHandler final : public ActorShellInboundAdapter {

    public:
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
    };
}
