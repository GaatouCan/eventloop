#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    class ActorContext;

    class ACTOR_API ActorTimer final {

    public:
        explicit ActorTimer(ActorContext *ctx);
        ~ActorTimer();

    private:
        ActorContext * const ctx_;
    };
}
