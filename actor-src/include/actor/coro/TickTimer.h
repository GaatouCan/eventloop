#pragma once

#include "actor/coro/AsyncObject.h"
#include "actor/coro/CoroutineActorShell.h"

#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>
#include <concepts>
#include <cstdint>
#include <system_error>
#include <utility>

namespace uranus::actor::coro {

    class CoroutineActorShell;

    template<class Executor = asio::any_io_executor>
    class BasicTickTimer final : public AsyncObject {

        template<class>
        friend class BasicTickTimer;

    public:
        using executor_type = Executor;

        template<class OtherExecutor>
        struct rebind_executor {
            using other = BasicTickTimer<OtherExecutor>;
        };

        explicit BasicTickTimer(CoroutineActorShell *shell);
        BasicTickTimer(CoroutineActorShell *shell, const executor_type &executor);

        BasicTickTimer(BasicTickTimer &&other) noexcept ;

        template<class OtherExecutor>
        requires std::convertible_to<OtherExecutor, Executor>
        BasicTickTimer(BasicTickTimer<OtherExecutor> &&other);

        [[nodiscard]] executor_type get_executor() const noexcept;

    private:
        CoroutineActorShell *const shell_;
        executor_type executor_;
        asio::any_completion_handler<void(uint32_t, std::error_code)> handler_;
    };

    using TickTimer = BasicTickTimer<>;
}

#include "actor/coro/internal/TickTimer.inl"
