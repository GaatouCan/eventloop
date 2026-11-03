#pragma once

#include "actor/coro/AsyncObject.h"
#include "actor/coro/CoroutineActorShell.h"

#include <asio/any_completion_handler.hpp>

namespace uranus::actor::coro {

    class CoroutineActorShell;

    class ACTOR_API TickTimer final : public AsyncObject {
    public:
        explicit TickTimer(CoroutineActorShell *shell);

    private:
        CoroutineActorShell *const shell_;
        asio::any_completion_handler<void(uint32_t, std::error_code)> handler_;
    };
}
