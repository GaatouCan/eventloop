#pragma once

#include "actor/BaseActor.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/player/PlayerID.h"

#include <common/AttributeKey.h>

namespace uranus::actor::player {

    ACTOR_API extern const common::AttributeKey<PlayerID> kPlayerIDKey;

    /***************************************************************************
     * 绑定到 PlayerShell 的玩家业务基类。继承 BaseActor 的包处理和请求回调，
     * 通过 get_executor() 可把协程调度到该玩家的执行器。
     **************************************************************************/
    class ACTOR_API BasePlayer : public BaseActor {

    public:
        explicit BasePlayer(ActorContext *ctx);
        ~BasePlayer() override;

        // 供业务代码在重连后恢复玩家状态。默认换绑流程只触发 channelRebind，
        // 需要此回调时，由自定义处理器在新连接绑定后显式调用。
        virtual void onReconnect() = 0;

        [[nodiscard]] async::AsyncActorShell::ExecutorAdapter get_executor() const noexcept;
    };
}
