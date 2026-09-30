#pragma once

#include "PlayerShellHandler.h"

#include <actor/Envelope.h>

namespace uranus::runtime {

    using actor::Envelope;
    using std::exception;
    using std::shared_ptr;

    class PlayerShellHandlerContext;
    class PlayerChannel;

    class RUNTIME_API PlayerShellInboundHandler : public PlayerShellHandler {

    public:
        PlayerShellInboundHandler();
        ~PlayerShellInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void OnShellActive(PlayerShellHandlerContext *ctx) = 0;
        virtual void OnShellInactive(PlayerShellHandlerContext *ctx) = 0;

        virtual void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) = 0;

        virtual void OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) = 0;

        virtual void OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) = 0;
    };
}
