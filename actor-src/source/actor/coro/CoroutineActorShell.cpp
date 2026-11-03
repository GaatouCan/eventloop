#include "actor/coro/CoroutineActorShell.h"

namespace uranus::actor::coro {
    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {
    }

    AsioExecutionContext &CoroutineActorShell::GetAsioExecutionContext() {
        return exec_ctx_;
    }

    AsioExecutorAdapter CoroutineActorShell::get_executor() {
        return AsioExecutorAdapter{this};
    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {
    }

    void CoroutineActorShell::Dispose() {
        // TODO:
        AbstractActorShell::Dispose();
    }
}
