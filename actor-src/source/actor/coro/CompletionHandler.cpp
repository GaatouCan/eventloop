#include "actor/coro/CompletionHandler.h"

namespace uranus::actor {
    BaseCompletionHandler::BaseCompletionHandler(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    BaseCompletionHandler::~BaseCompletionHandler() = default;
}
