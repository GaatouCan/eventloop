#pragma once

#include "actor/ActorShellInboundInvoker.h"

namespace uranus::actor {

    class DataAsset;

    class ACTOR_API ServiceShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        ServiceShellInboundInvoker();
        ~ServiceShellInboundInvoker() override;

        virtual void FireShellInitial(const DataAsset *data) = 0;
    };
}
