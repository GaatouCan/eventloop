#pragma once

#include "actor/ActorShellOutboundInvoker.h"

#include <absl/functional/any_invocable.h>

namespace uranus::actor {

    class PlayerShell;
    class BasePlayer;

    using absl::AnyInvocable;
    using TimePoint = std::chrono::steady_clock::time_point;
    using PlayerTimerCallback = AnyInvocable<void(BasePlayer *, TimePoint)>;

    class ACTOR_API PlayerShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        PlayerShellOutboundInvoker();
        ~PlayerShellOutboundInvoker() override;

        [[nodiscard]] virtual PlayerShell *GetPlayerShell() const = 0;
        [[nodiscard]] virtual BasePlayer *GetPlayer() const = 0;

        virtual int32_t CreateTimer(PlayerTimerCallback &&cb, int64_t tick, int32_t rate) = 0;
        virtual void CancelTimer(int32_t tid) = 0;
    };
}
