#pragma once

#include "actor/actor.export.h"

#include <memory>
#include <asio/awaitable.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/execution/blocking.hpp>
#include <asio/execution/context.hpp>
#include <asio/execution_context.hpp>

namespace uranus::actor::coro {

    using std::shared_ptr;
    using std::weak_ptr;

    class CoroutineActorShell;

    class ACTOR_API AsioExecutorAdapter final {

    public:
        AsioExecutorAdapter();
        ~AsioExecutorAdapter();

        explicit AsioExecutorAdapter(CoroutineActorShell *shell);

        AsioExecutorAdapter(const AsioExecutorAdapter &rhs) noexcept;
        AsioExecutorAdapter &operator=(const AsioExecutorAdapter &rhs) noexcept;

        AsioExecutorAdapter(AsioExecutorAdapter &&rhs) noexcept;
        AsioExecutorAdapter &operator=(AsioExecutorAdapter &&rhs) noexcept;

        bool operator==(const AsioExecutorAdapter &rhs) const noexcept;

        [[nodiscard]] asio::execution::blocking_t query(asio::execution::blocking_t) const noexcept;
        [[nodiscard]] asio::execution_context &query(asio::execution::context_t) const noexcept;

        [[nodiscard]] AsioExecutorAdapter require(asio::execution::blocking_t::never_t) const noexcept;
        [[nodiscard]] AsioExecutorAdapter require(asio::execution::blocking_t::possibly_t) const noexcept;

        template<class Fn>
        void execute(Fn &&fn) const;

        [[nodiscard]] CoroutineActorShell *GetActorShell() const;

    private:
        CoroutineActorShell * shell_;
        bool enqueue_;
    };
}
