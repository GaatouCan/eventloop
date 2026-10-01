#pragma once

#include "actor/ActorShellInboundInvoker.h"

namespace uranus::actor {

    class ACTOR_API ServiceShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        ServiceShellInboundInvoker();
        ~ServiceShellInboundInvoker() override;

        virtual void FireShellInitial() = 0;
    };
}
