#pragma once

#include "actor/coro/AsyncObject.h"
#include "actor/coro/CoroutineActorShell.h"

#include <asio/any_completion_handler.hpp>

namespace uranus::actor::coro {

    class CoroutineActorShell;

    class ACTOR_API TickTimer final : public AsyncObject {
    public:
        explicit TickTimer(CoroutineActorShell *shell);

        template<asio::completion_handler_for<void(uint32_t, std::error_code)> CompletionToken>
        auto AsyncWait(int64_t tick, CompletionToken &&token = ActorUseAwaitable{});

    private:
        CoroutineActorShell *const shell_;
        asio::any_completion_handler<void(uint32_t, std::error_code)> handler_;
    };

    template<asio::completion_handler_for<void(uint32_t, std::error_code)> CompletionToken>
    auto TickTimer::AsyncWait(int64_t tick, CompletionToken &&token) {
        auto init = [this](asio::completion_handler_for<void(uint32_t, std::error_code)> auto handle, const int64_t t) {
            handler_ = std::move(handle);
            shell_->ExpireAfter(t, 1);
        };
        return asio::async_initiate<CompletionToken, void(uint32_t, std::error_code)>(init, token, tick);
    }
}
