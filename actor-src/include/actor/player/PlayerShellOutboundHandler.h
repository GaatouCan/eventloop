#pragma once

#include "actor/ActorShellOutboundHandler.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor::player {

    using PackageUnique = Package::PackageUnique;

    class PlayerShellHandlerContext;

    /***************************************************************************
     * 玩家出站处理器。实现 ActorShellOutboundHandler 的三种发送操作，
     * 通过 getOutboundMask() 选择 PlayerShellHandlerMask 中的发送事件。
     * 内置路由可向绑定的客户端或服务发送普通包，请求和响应只发往服务。
     * 要在内置路由前拦截发送，将处理器排在 player.outbound.common 之后。
     **************************************************************************/
    class ACTOR_API PlayerShellOutboundHandler : public virtual PlayerShellHandler,
                                                 public virtual ActorShellOutboundHandler {

    public:
        PlayerShellOutboundHandler();
        ~PlayerShellOutboundHandler() override;

        [[nodiscard]] int getInboundMask() const override { return 0; }
    };
}
