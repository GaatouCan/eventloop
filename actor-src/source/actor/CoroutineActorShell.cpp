#include "actor/CoroutineActorShell.h"

namespace uranus::actor {

    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {

    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {

    }

    void CoroutineActorShell::Dispose() {
        // TODO:
        AbstractActorShell::Dispose();
    }
}
