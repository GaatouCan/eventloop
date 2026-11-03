#pragma once

#include "actor.export.h"

#include <common/noncopy.h>


namespace uranus::actor::coro {

    class ACTOR_API AsyncObject {

    public:
        AsyncObject();
        virtual ~AsyncObject();

        DISABLE_COPY(AsyncObject)
    };
}
