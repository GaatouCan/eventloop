#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShellInboundHandler.h>

namespace uranus::runtime {

    using std::shared_ptr;
    using std::exception;
    using actor::Envelope;
    using actor::DataAsset;
    using actor::PlayerChannel;
    using actor::PlayerShellInboundHandler;
    using actor::PlayerShellHandlerContext;

    class RUNTIME_API PlayerInboundHandler final : public PlayerShellInboundHandler {

    public:
        PlayerInboundHandler();
        ~PlayerInboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override;

        void OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void OnShellActive(PlayerShellHandlerContext *ctx) override;
        void OnShellInactive(PlayerShellHandlerContext *ctx) override;

        void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        void OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) override;

        void OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) override;

    private:
        int32_t timer_id_;
    };
}
