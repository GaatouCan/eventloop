#pragma once

#include "actor/ActorShellOutboundInvoker.h"


namespace uranus::actor {

    class PlayerShell;
    class BasePlayer;

    class ACTOR_API PlayerShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        PlayerShellOutboundInvoker();
        ~PlayerShellOutboundInvoker() override;

        [[nodiscard]] virtual PlayerShell *GetPlayerShell() const = 0;
        [[nodiscard]] virtual BasePlayer *GetPlayer() const = 0;
    };
}
