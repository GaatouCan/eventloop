#include "actor/coro/CompletionHandler.h"

namespace uranus::actor {
    BaseCompletionHandler::BaseCompletionHandler(CoroutineActorShell *shell)
        : shell_(shell), id_(-1) {
    }

    BaseCompletionHandler::~BaseCompletionHandler() = default;
}
