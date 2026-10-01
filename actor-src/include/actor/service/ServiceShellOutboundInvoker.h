#pragma once

#include "actor/ActorShellOutboundInvoker.h"

namespace uranus::actor {

    class ServiceShell;;

    class ACTOR_API ServiceShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        ServiceShellOutboundInvoker();
        ~ServiceShellOutboundInvoker() override;

        [[nodiscard]] virtual ServiceShell *GetServiceShell() const = 0;
    };
}
