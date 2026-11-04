#pragma once

#include "actor/ActorShellInboundHandler.h"

namespace uranus::actor::async {

    class ACTOR_API AsyncInboundHandler final : public ActorShellInboundHandler {

    public:
        [[nodiscard]] int GetInboundMask() const override {
            return static_cast<int>(ActorShellHandlerMask::kReceived);
        }

        void OnShellActive(ActorShellHandlerContext *ctx) override {}
        void OnShellInactive(ActorShellHandlerContext *ctx) override {}

        void OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
        void OnExceptionCaught(ActorShellHandlerContext *ctx, const exception &e) override {}
    };
}
