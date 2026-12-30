#pragma once

#include "actor/player/PlayerShellInboundHandler.h"

namespace uranus::actor::player {

    class ACTOR_API PlayerShellInboundAdapter : public PlayerShellInboundHandler {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void playerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;
        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void handleBeginProcess(ActorShellHandlerContext *ctx) override;
        void handleAfterProcess(ActorShellHandlerContext *ctx) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;
    };
}