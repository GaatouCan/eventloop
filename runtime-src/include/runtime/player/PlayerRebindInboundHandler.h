#pragma once

#include "runtime/runtime.export.h"

#include <actor/async/TickTimer.h>
#include <actor/player/PlayerChannel.h>
#include <actor/player/PlayerShellInboundAdapter.h>

namespace uranus::runtime {

    using std::shared_ptr;
    using std::unique_ptr;
    using std::make_unique;
    using network::default_token;
    using actor::Envelope;
    using actor::ActorShellHandlerContext;
    using actor::async::TickTimer;
    using actor::player::PlayerShellInboundAdapter;
    using actor::player::PlayerShellHandlerContext;
    using actor::player::PlayerChannel;


    class RUNTIME_API PlayerRebindInboundHandler final : public PlayerShellInboundAdapter {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        // 空函数体 不生效
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;

    private:
        unique_ptr<default_token::as_default_on_t<TickTimer<>>> timer_;
    };
}