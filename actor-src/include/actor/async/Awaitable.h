#pragma once

#include "actor/actor.export.h"

#include <cassert>
#include <concepts>
#include <coroutine>
#include <optional>
#include <utility>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::suspend_always;
    using std::suspend_never;
    using std::coroutine_handle;
    using std::optional;
    using std::exception_ptr;

    class AsyncActorShell;

    template<class T>
    class Awaitable;

    namespace detail {

        class ACTOR_API BasePromise {

        public:
            BasePromise();

            DISABLE_COPY_MOVE(BasePromise)

            suspend_always initial_suspend() noexcept;
            void unhandled_exception() noexcept;

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;
            exception_ptr exception_;
        };

        template<class T>
        class Promise final : public BasePromise {
        public:
            Awaitable<T> get_return_object() noexcept;

            auto final_suspend() noexcept {
                struct Awaiter final {
                    bool await_ready() noexcept { return false; }
                    auto await_suspend(coroutine_handle<Promise> coro) noexcept {
                        return coro.promise().continuation_;
                    }
                    void await_resume() noexcept {}
                };
                return Awaiter{};
            }

            template<class U = T>
            void return_value(U &&val) {
                value_.emplace(std::forward<U>(val));
            }

            T & result() & {
                assert(value_);
                return *value_;
            }

            T && result() && {
                assert(value_);
                return std::move(*value_);
            }

        private:
            optional<T> value_;
        };

        template<>
        class Promise<void> final : public BasePromise {
        public:
            auto final_suspend() noexcept {
                struct FinalAwaiter final {
                    bool await_ready() noexcept { return false; }
                    auto await_suspend(coroutine_handle<Promise> coro) noexcept {
                        return coro.promise().continuation_;
                    }
                    void await_resume() noexcept {}
                };
                return FinalAwaiter{};
            }

            Awaitable<void> get_return_object() noexcept;

            inline void return_void() noexcept {}
        };

        template<class T>
        class BaseAwaiter {

        public:
            BaseAwaiter() = delete;

            explicit BaseAwaiter(coroutine_handle<Promise<T>> coro)
                : handle(coro) {

            }

            ~BaseAwaiter() {
                if (handle) {
                    handle.destroy();
                }
            }

            DISABLE_COPY(BaseAwaiter)

            BaseAwaiter(BaseAwaiter &&rhs) noexcept
                : handle(std::exchange(rhs.handle, nullptr)) {

            }

            BaseAwaiter &operator=(BaseAwaiter &&rhs) noexcept {
                if (this != &rhs) {
                    std::swap(handle, rhs.handle);
                }
                return *this;
            }

            bool await_ready() const noexcept {
                return false;
            }

            auto await_resume() noexcept {
                if constexpr (std::is_void_v<T>) {
                    handle.promise().result();
                    handle.destroy();
                    handle = nullptr;
                } else {
                    auto res = std::move(handle.promise()).result();
                    handle.destroy();
                    handle = nullptr;
                    return res;
                }
            }

            template<typename PromiseType>
            inline auto await_suspend(coroutine_handle<PromiseType> coro) noexcept {
                static_assert(std::derived_from<PromiseType, BasePromise>);
                this->handle.promise().continuation_ = coro;
                return this->handle;
            }

        public:
            coroutine_handle<Promise<T>> handle;
        };

        template<class T>
        class BaseAwaitable {
        public:
            using promise_type = Promise<T>;

            BaseAwaitable() = delete;

            explicit BaseAwaitable(coroutine_handle<Promise<T>> coro) noexcept
                : coro_(coro) {
            }

            ~BaseAwaitable() {
                if (coro_) {
                    coro_.destroy();
                    coro_ = nullptr;
                }
            }

            DISABLE_COPY(BaseAwaitable)

            BaseAwaitable(BaseAwaitable &&rhs) noexcept
                : coro_(std::exchange(rhs.coro_, nullptr)) {
            }

            BaseAwaitable &operator=(BaseAwaitable &&rhs) noexcept {
                if (this != &rhs) {
                    if (coro_) {
                        coro_.destroy();
                        coro_ = nullptr;
                    }
                    coro_ = std::exchange(rhs.coro_, nullptr);
                }
                return *this;
            }

            [[nodiscard]] AsyncActorShell *shell() const noexcept {
                return coro_.promise().shell_;
            }

            auto operator co_await() noexcept {
                class ValueAwaiter final : public BaseAwaiter<T> {
                public:
                    explicit ValueAwaiter(coroutine_handle<promise_type> coro) noexcept
                        : BaseAwaiter<T>(coro) {
                    }
                };

                return ValueAwaiter(std::exchange(coro_, nullptr));
            }

        protected:
            coroutine_handle<promise_type> coro_;
        };
    }

    template<class T = void>
    class [[nodiscard]] Awaitable final : public detail::BaseAwaitable<T> {

    public:
        using promise_type = detail::BaseAwaitable<T>::promise_type;

        Awaitable() = delete;

        explicit Awaitable(coroutine_handle<promise_type> coro) noexcept
            : detail::BaseAwaitable<T>(coro) {
        }

        ~Awaitable() = default;

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&rhs) noexcept
            : detail::BaseAwaitable<T>(std::move(rhs)) {
        }

        Awaitable &operator=(Awaitable &&rhs) noexcept {
            if (this != &rhs) {
                detail::BaseAwaitable<T>::operator=(std::move(rhs));
            }
            return *this;
        }
    };

    namespace detail {
        template<class T>
        Awaitable<T> Promise<T>::get_return_object() noexcept {
            return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
        }

        inline Awaitable<> Promise<void>::get_return_object() noexcept {
            return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
        }
    }
}
