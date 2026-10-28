#include "actor/coro/CompletionHandler.h"

namespace uranus::actor {
    BaseCompletionHandler::BaseCompletionHandler(CoroutineActorShell *shell, AsyncObject *obj)
        : shell_(shell),
          owner_(obj),
          id_(-1) {
    }

    BaseCompletionHandler::~BaseCompletionHandler() = default;
}
