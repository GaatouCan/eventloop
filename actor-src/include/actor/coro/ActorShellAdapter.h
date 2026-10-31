#pragma once

#include "actor/actor.export.h"

namespace uranus::actor::coro {

    class CoroutineActorShell;

    class ACTOR_API ActorShellAdapter final {

    public:
        ActorShellAdapter();
        ~ActorShellAdapter();

    private:
        CoroutineActorShell * shell_;
    };
}
