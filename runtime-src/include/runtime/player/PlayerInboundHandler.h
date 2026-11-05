#pragma once

#include "runtime/runtime.export.h"

#include <actor/async/TickTimer.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShellInboundHandler.h>

namespace uranus::runtime {

    using std::shared_ptr;
    using std::unique_ptr;
    using std::make_unique;
    using std::exception;
    using default_token = asio::as_tuple_t<asio::use_awaitable_t<>>;
    using TickTimer = default_token::as_default_on_t<actor::async::TickTimer<>>;
    using actor::Envelope;
    using actor::DataAsset;
    using actor::PlayerChannel;
    using actor::PlayerShellInboundHandler;
    using actor::PlayerShellHandlerContext;
    using actor::ActorShellHandlerContext;

    class RUNTIME_API PlayerInboundHandler final : public PlayerShellInboundHandler {

    public:
        PlayerInboundHandler();
        ~PlayerInboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override;

        void OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void OnShellActive(ActorShellHandlerContext *ctx) override;
        void OnShellInactive(ActorShellHandlerContext *ctx) override;

        void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        void OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void OnExceptionCaught(ActorShellHandlerContext *ctx, const exception &e) override;

    private:
        unique_ptr<TickTimer> timer_;
    };
}
