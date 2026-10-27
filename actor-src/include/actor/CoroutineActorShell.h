#pragma once

#include "actor/AbstractActorShell.h"

namespace uranus::actor {

    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;
    };
}
