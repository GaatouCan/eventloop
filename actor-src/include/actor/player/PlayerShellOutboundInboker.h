#pragma once

#include "actor/ActorShellOutboundInvoker.h"

namespace uranus::actor::player {

    class PlayerShell;
    class BasePlayer;

    /***************************************************************************
     * 在通用发送接口上提供玩家相关查询。处理器可从玩家上下文取得 Shell 和业务实例，
     * 查询结果均为借用指针。
     **************************************************************************/
    class ACTOR_API PlayerShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        PlayerShellOutboundInvoker();
        ~PlayerShellOutboundInvoker() override;

        // 从流水线或上下文取得关联的玩家 Shell。直接在 PlayerShell 上调用时当前实现返回 nullptr。
        [[nodiscard]] virtual PlayerShell *getPlayerShell() const = 0;

        // 返回 Shell 绑定的玩家实例，尚未绑定时返回 nullptr。
        [[nodiscard]] virtual BasePlayer *getPlayer() const = 0;
    };
}
