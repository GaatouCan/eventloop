#pragma once

#include "actor/ActorShellPipeline.h"
#include "actor/player/PlayerShellInboundInvoker.h"
#include "actor/player/PlayerShellOutboundInboker.h"


namespace uranus::actor::player {

    /***************************************************************************
     * 每个 PlayerShell 持有一条玩家流水线。它在通用的收发和生命周期事件之外，
     * 还负责分发玩家初始化和连接换绑事件。
     **************************************************************************/
    class ACTOR_API PlayerShellPipeline : public ActorShellPipeline,
                                          public virtual PlayerShellInboundInvoker,
                                          public virtual PlayerShellOutboundInvoker {
    public:
        PlayerShellPipeline();
        ~PlayerShellPipeline() override;
    };
}
