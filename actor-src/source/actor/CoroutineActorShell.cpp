#include "actor/CoroutineActorShell.h"

#include <vector>

namespace uranus::actor {

    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {
    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {

        AbstractActorShell::HandleExecutable(std::move(evl));
    }

    void CoroutineActorShell::Dispose() {

    }
}
