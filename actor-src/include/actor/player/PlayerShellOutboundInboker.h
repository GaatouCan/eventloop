#pragma once

#include "actor/ActorShellOutboundInvoker.h"

namespace uranus::actor::player {

    class PlayerShell;
    class BasePlayer;

    class ACTOR_API PlayerShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        PlayerShellOutboundInvoker();
        ~PlayerShellOutboundInvoker() override;

        [[nodiscard]] virtual PlayerShell *getPlayerShell() const = 0;
        [[nodiscard]] virtual BasePlayer *getPlayer() const = 0;
    };
}
