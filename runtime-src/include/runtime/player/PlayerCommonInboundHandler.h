#pragma once

#include "runtime/runtime.export.h"

#include <actor/async/TickTimer.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShellInboundHandler.h>


namespace uranus::runtime {

    using std::error_code;
    using std::exception_ptr;
    using std::shared_ptr;
    using std::unique_ptr;
    using std::make_unique;
    using default_token = asio::as_tuple_t<asio::use_awaitable_t<>>;
    using actor::Envelope;
    using actor::DataAsset;
    using actor::player::PlayerChannel;
    using actor::player::PlayerShellInboundHandler;
    using actor::player::PlayerShellHandlerContext;
    using actor::ActorShellHandlerContext;
    using actor::async::TickTimer;
    using network::default_token;

    class RUNTIME_API PlayerCommonInboundHandler final : public PlayerShellInboundHandler {

    public:
        PlayerCommonInboundHandler();
        ~PlayerCommonInboundHandler() override;

        [[nodiscard]] int getInboundMask() const override;

        void playerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void actorShellActive(ActorShellHandlerContext *ctx) override;
        void actorShellInactive(ActorShellHandlerContext *ctx) override;

        void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;
        void handleDispose(ActorShellHandlerContext *ctx, Envelope &&evl) override;

        void handleErrorCode(ActorShellHandlerContext *ctx, error_code ec) override;
        void caughtException(ActorShellHandlerContext *ctx, exception_ptr ex) noexcept override;

    private:
        unique_ptr<default_token::as_default_on_t<TickTimer<>>> timer_;
    };
}
