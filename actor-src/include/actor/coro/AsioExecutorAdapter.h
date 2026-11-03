#pragma once

#include "actor/actor.export.h"

#include <memory>
#include <asio/awaitable.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/execution/blocking.hpp>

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

        [[nodiscard]] AsioExecutorAdapter require(asio::execution::blocking_t::never_t) const noexcept;
        [[nodiscard]] AsioExecutorAdapter require(asio::execution::blocking_t::possibly_t) const noexcept;

        template<class Fn>
        void execute(Fn &&fn) const;

        [[nodiscard]] shared_ptr<CoroutineActorShell> GetActorShell() const;

    private:
        weak_ptr<CoroutineActorShell> shell_;
        bool enqueue_;
    };

    template<class T>
    using ActorAwaitable = asio::awaitable<T, AsioExecutorAdapter>;

    using ActorUseAwaitable = asio::use_awaitable_t<AsioExecutorAdapter>;
}
