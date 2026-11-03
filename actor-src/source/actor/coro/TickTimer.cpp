#include "actor/coro/TickTimer.h"

namespace uranus::actor::coro {
    TickTimer::TickTimer(CoroutineActorShell *shell)
        : shell_(shell) {
    }
}
