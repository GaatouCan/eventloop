#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    class ActorShell;

    class ACTOR_API ActorTimer final {

    public:
        explicit ActorTimer(ActorShell *shell);
        ~ActorTimer();

    private:
        ActorShell * const shell_;
    };
}
