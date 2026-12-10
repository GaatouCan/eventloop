#include "actor/async/RemoteSessionService.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    execution_context::id RemoteSessionService::id{};

    RemoteSessionService::RemoteSessionService(asio::execution_context &owner)
        : service(owner) {
    }

    RemoteSessionService::~RemoteSessionService() {
    }

    void RemoteSessionService::shutdown() {
    }

    AsyncActorShell *RemoteSessionService::shell() noexcept {
        return static_cast<AsyncActorShell *>(&context());
    }
}
