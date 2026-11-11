#pragma once

#include "actor/ActorShellOutboundInvoker.h"

namespace uranus::actor::service {

    class ServiceShell;
    class BaseService;

    class ACTOR_API ServiceShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        ServiceShellOutboundInvoker();
        ~ServiceShellOutboundInvoker() override;

        [[nodiscard]] virtual ServiceShell *getServiceShell() const = 0;
        [[nodiscard]] virtual BaseService *getService() const = 0;
    };
}
