#pragma once

#include "actor/ActorShellInboundInvoker.h"


namespace uranus::actor {
    class DataAsset;
}

namespace uranus::actor::service {

    class ACTOR_API ServiceShellInboundInvoker : public virtual ActorShellInboundInvoker {

    public:
        ServiceShellInboundInvoker();
        ~ServiceShellInboundInvoker() override;

        virtual void fireServiceInitial(DataAsset *data) = 0;
    };
}
