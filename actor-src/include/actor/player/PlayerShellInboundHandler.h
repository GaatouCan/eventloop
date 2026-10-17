#pragma once

#include "actor/Envelope.h"
#include "actor/player/PlayerShellHandler.h"

namespace uranus::actor {

    using std::exception;
    using std::shared_ptr;

    class PlayerShellHandlerContext;
    class PlayerChannel;
    class DataAsset;

    class ACTOR_API PlayerShellInboundHandler : public virtual PlayerShellHandler {

    public:
        PlayerShellInboundHandler();
        ~PlayerShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;
        virtual void OnShellActive(PlayerShellHandlerContext *ctx) = 0;
        virtual void OnShellInactive(PlayerShellHandlerContext *ctx) = 0;

        virtual void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) = 0;

        virtual void OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) = 0;
    };
}
