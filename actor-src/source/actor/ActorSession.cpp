#include "actor/ActorSession.h"

namespace uranus::actor {
    ActorSession::ActorSession(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    ActorSession::~ActorSession() {
    }
}
