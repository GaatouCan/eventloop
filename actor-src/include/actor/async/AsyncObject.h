#pragma once

#include "actor/actor.export.h"

#include <common/noncopy.h>


namespace uranus::actor::async {

    class ACTOR_API AsyncObject {

    public:
        AsyncObject();
        virtual ~AsyncObject();

        DISABLE_COPY(AsyncObject)

        virtual void Cancel() = 0;
    };
}
