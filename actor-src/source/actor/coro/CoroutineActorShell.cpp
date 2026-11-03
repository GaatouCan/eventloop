#include "actor/coro/CoroutineActorShell.h"

namespace uranus::actor::coro {

    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {

    }

    ActorShellAdapter CoroutineActorShell::GetExecutor() {
        return ActorShellAdapter(this);
    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {

    }

    void CoroutineActorShell::Dispose() {
        // TODO:
        AbstractActorShell::Dispose();
    }
}
