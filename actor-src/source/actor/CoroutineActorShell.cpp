#include "actor/CoroutineActorShell.h"

namespace uranus::actor {
    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
    }

    CoroutineActorShell::~CoroutineActorShell() {
    }
}
