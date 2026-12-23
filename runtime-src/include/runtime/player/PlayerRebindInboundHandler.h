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

    /**
     * 仅订阅 kRebind，管理玩家断线后的重连等待时间。
     * 本处理器消费换绑事件，不调用 onReconnect。业务处理器如需监听换绑，
     * 应排在本处理器之前，并调用 ctx->fireChannelRebind(ch) 继续传递事件。
     **/
    class RUNTIME_API PlayerRebindInboundHandler final : public PlayerShellInboundAdapter {

    public:
        [[nodiscard]] int getInboundMask() const override;

        // ch 为空时开始或重置 500 tick（约 5 秒）的等待，到期后由 PlayerManager 移除玩家。
        // ch 非空时取消已有的等待，保留当前玩家实例。
        void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        // 未订阅 kReceived，流水线不会向本处理器分发信封。
        void handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) override;

    private:
        unique_ptr<default_token::as_default_on_t<TickTimer<>>> timer_;
    };
}