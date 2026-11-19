#pragma once

#include "actor/ActorShellOutboundInvoker.h"

#include <common/AttributeMap.h>
#include <common/noncopy.h>


namespace uranus::actor {

    using common::AttributeMap;

    class ACTOR_API ActorContext : public virtual AttributeMap, public virtual ActorShellOutboundInvoker {

    public:
        ActorContext();
        ~ActorContext() override;

        DISABLE_COPY_MOVE(ActorContext)
    };
}
