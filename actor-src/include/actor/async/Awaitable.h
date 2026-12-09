#pragma once

#include "actor/actor.export.h"

#include <concepts>
#include <coroutine>
#include <type_traits>
#include <variant>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::coroutine_handle;

    template<class T>
    class Awaitable;

    class AsyncActorShell;

    namespace detail {

        using std::variant;
        using std::suspend_always;

        template<class T>
        struct CurrentAsyncActorShell final {
            constexpr CurrentAsyncActorShell() noexcept = default;
        };

        template<class T>
        class Promise final {

        public:
            Promise() noexcept;

            DISABLE_COPY_MOVE(Promise)

            Awaitable<T> get_return_object() noexcept;

            constexpr suspend_always initial_suspend() noexcept;
            constexpr auto final_suspend() noexcept;

            template<class V = T>
            void return_value(V &&val) noexcept(std::is_nothrow_constructible_v<T, V&&>) requires std::is_convertible_v<V&&, T>;

            void unhandled_exception() noexcept;

            T & result() &;
            T && result() &&;

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept;

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept;

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept;

            template<class Func>
            auto await_transform(Func func) noexcept(std::is_nothrow_move_constructible_v<Func>)
            requires std::invocable<Func &, Promise *> && std::same_as<std::invoke_result_t<Func &, Promise *>, void>;

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            variant<std::monostate, T> value_;
        };

        template<>
        class ACTOR_API Promise<void> final {

        public:
            struct FinalAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept;
                coroutine_handle<> await_suspend(coroutine_handle<Promise> h) noexcept;
                constexpr void await_resume() noexcept;
            };

            Promise() noexcept;

            DISABLE_COPY_MOVE(Promise)

            Awaitable<void> get_return_object() noexcept;

            constexpr suspend_always initial_suspend() noexcept;
            constexpr FinalAwaiter final_suspend() noexcept;

            void unhandled_exception() noexcept;
            constexpr void return_void() noexcept;

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept;

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept;

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept;

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;
        };
    }

    template<class T = void>
    class Awaitable final {

        friend class AsyncActorShell;

    public:
        using promise_type = detail::Promise<T>;

        struct Awaiter final {
            coroutine_handle<promise_type> handle;

            explicit Awaiter(coroutine_handle<promise_type> coro) noexcept;

            DISABLE_COPY_MOVE(Awaiter)

            ~Awaiter();

            [[nodiscard]] constexpr bool await_ready() const noexcept;

            template<class PromiseType>
            auto await_suspend(coroutine_handle<PromiseType> h) noexcept;

            auto await_resume();
        };

        Awaitable() = delete;

        explicit Awaitable(coroutine_handle<promise_type> coro) noexcept;
        ~Awaitable();

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&rhs) noexcept;
        Awaitable &operator=(Awaitable &&rhs) noexcept;

        [[nodiscard]] AsyncActorShell *shell() const noexcept;

        auto operator co_await() noexcept;

    private:
        coroutine_handle<promise_type> coro_;
    };

}
