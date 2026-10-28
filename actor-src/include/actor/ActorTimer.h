#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    class CoroutineActorShell;

    class ACTOR_API ActorTimer final {

    public:
        explicit ActorTimer(CoroutineActorShell *shell);
        ~ActorTimer();

    private:
        CoroutineActorShell * const shell_;
    };
}
