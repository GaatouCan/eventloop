#pragma once

#include "actor.export.h"

#include <common/noncopy.h>

namespace uranus::actor {

    class ACTOR_API BaseActor {

    public:
        BaseActor();
        virtual ~BaseActor();

        DISABLE_COPY_MOVE(BaseActor)
    };
}
