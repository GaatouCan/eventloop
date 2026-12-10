#include "actor/async/TickTimer.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    TickTimer::TickTimer(AsyncActorShell *shell)
        : BaseTickTimer(shell) {
    }

    TickTimer::~TickTimer() {
    }
}
