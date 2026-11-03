#pragma once

#include "actor/coro/AsyncObject.h"
#include "actor/coro/CoroutineActorShell.h"

#include <concepts>
#include <system_error>
#include <utility>
#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>

namespace uranus::actor::coro {

    using std::error_code;
    using asio::any_completion_handler;
    using asio::completion_handler_for;
    using asio::completion_token_for;

    class CoroutineActorShell;

    template<class Executor = asio::any_io_executor>
    class TickTimer final : public AsyncObject {

        template<class>
        friend class TickTimer;

    public:
        using executor_type = Executor;

        template<class OtherExecutor>
        struct rebind_executor {
            using other = TickTimer<OtherExecutor>;
        };

        explicit TickTimer(CoroutineActorShell *shell);

        TickTimer(TickTimer &&other) noexcept;

        template<class OtherExecutor>
        requires std::convertible_to<OtherExecutor, Executor>
        TickTimer(TickTimer<OtherExecutor> &&other);

        [[nodiscard]] executor_type get_executor() const noexcept;

        template<completion_token_for<void(uint32_t, error_code)> CompleteToken = asio::default_completion_token_t<executor_type>>
        auto AsyncWait(int64_t tick, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});

    private:
        CoroutineActorShell *const shell_;
        any_completion_handler<void(uint32_t, error_code)> handler_;
    };

    template<class Executor>
    TickTimer<Executor>::TickTimer(CoroutineActorShell *shell)
        : shell_(shell) {
    }

    template<class Executor>
    TickTimer<Executor>::TickTimer(TickTimer &&other) noexcept
        : shell_(other.shell_),
          handler_(std::move(other.handler_)) {
    }

    template<class Executor>
    template<class OtherExecutor>
    requires std::convertible_to<OtherExecutor, Executor>
    TickTimer<Executor>::TickTimer(TickTimer<OtherExecutor> &&other)
        : shell_(other.shell_),
          handler_(std::move(other.handler_)) {
    }

    template<class Executor>
    TickTimer<Executor>::executor_type TickTimer<Executor>::get_executor() const noexcept {
        return executor_type{shell_->get_executor()};
    }

    template<class Executor>
    template<completion_token_for<void(unsigned int, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWait(int64_t tick, CompleteToken &&token) {
        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, int64_t t) {
            handler_ = std::move(handle);
            // TODO:
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }
}
