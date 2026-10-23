#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    class ActorShell;

    class ACTOR_API Timer final {

    public:
        explicit Timer(ActorShell *shell);
        ~Timer();

    private:
        ActorShell * const shell_;
    };
}
