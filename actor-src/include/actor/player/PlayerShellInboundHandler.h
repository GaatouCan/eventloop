#pragma once

#include "actor/ActorShellInboundHandler.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::player {

    using std::shared_ptr;

    class PlayerShellHandlerContext;
    class PlayerChannel;

    /***************************************************************************
     * 玩家入站处理器。在通用 Shell 事件之外，处理首次绑定和连接变更。
     * 在 getInboundMask() 中选择 PlayerShellHandlerMask 的 kInitial、kRebind
     * 或其他需要的事件。仅观察事件时，需通过 ctx 转发给后续处理器。
     **************************************************************************/
    class ACTOR_API PlayerShellInboundHandler : public virtual PlayerShellHandler, public virtual ActorShellInboundHandler {

    public:
        PlayerShellInboundHandler();
        ~PlayerShellInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        // 玩家实例、ID 和初始连接绑定后，在 Shell 启动前同步调用。data 是可空的借用指针。
        // 调用 ctx->firePlayerInitial(ch, data) 可继续传递初始化事件。
        virtual void playerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) = 0;

        // 在玩家队列中更新绑定后调用。ch 为空表示断线，非空表示绑定新连接。
        // 调用 ctx->fireChannelRebind(ch) 让后续处理器处理断线计时或取消计时。
        virtual void channelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) = 0;
    };
}
