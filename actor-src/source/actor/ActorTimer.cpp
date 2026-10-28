#include "actor/ActorTimer.h"

namespace uranus::actor {
    ActorTimer::ActorTimer(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    ActorTimer::~ActorTimer() {
    }
}
