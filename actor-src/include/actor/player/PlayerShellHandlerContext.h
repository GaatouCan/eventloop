#pragma once

#include "actor/ActorShellHandlerContext.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    /***************************************************************************
     * 玩家流水线中的处理器上下文。用 getPlayer() 访问业务对象，
     * 用 getPlayerShell()->getBoundChannel() 查询当前连接，断线时可能为空。
     * 观察初始化或换绑时，用 firePlayerInitial 或 fireChannelRebind 继续传递事件。
     **************************************************************************/
    class ACTOR_API PlayerShellHandlerContext : public ActorShellHandlerContext,
                                                public virtual PlayerShellInboundInvoker,
                                                public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellHandlerContext();
        ~PlayerShellHandlerContext() override;
    };
}
