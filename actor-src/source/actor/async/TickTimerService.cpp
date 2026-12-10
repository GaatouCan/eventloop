#include "actor/async/TickTimerService.h"
#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    execution_context::id TickTimerService::id{};

    TickTimerService::TickTimerService(asio::execution_context &owner)
        : service(owner) {
    }

    TickTimerService::~TickTimerService() {
    }

    void TickTimerService::shutdown() {
    }

    AsyncActorShell *TickTimerService::shell() noexcept {
        return static_cast<AsyncActorShell *>(&context());
    }
}
