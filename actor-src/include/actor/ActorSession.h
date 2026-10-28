#pragma once

#include "actor.export.h"

namespace uranus::actor {

    class CoroutineActorShell;

    class ACTOR_API ActorSession final {

    public:
        explicit ActorSession(CoroutineActorShell *shell);
        ~ActorSession();

    private:
        CoroutineActorShell * const shell_;
    };
}
