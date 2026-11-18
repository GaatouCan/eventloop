#pragma once

#include "actor/actor.export.h"

#include <cassert>
#include <concepts>
#include <coroutine>
#include <exception>
#include <optional>
#include <utility>
#include <variant>
#include <common/noncopy.h>

#include "actor/async/detail/BasePromise.h"


namespace uranus::actor::async {

    using std::suspend_always;
    using std::suspend_never;
    using std::coroutine_handle;
    using std::variant;
    using std::exception_ptr;

    class AsyncActorShell;

    template<class T>
    class Awaitable;

    namespace detail {

        template<class T>
        struct CurrentActorShell {
            constexpr CurrentActorShell() noexcept = default;
        };

        // class ACTOR_API BasePromise {
        //
        // public:
        //     BasePromise();
        //
        //     explicit BasePromise(AsyncActorShell *shell);
        //
        //     DISABLE_COPY_MOVE(BasePromise)
        //
        //     suspend_always initial_suspend() noexcept;
        //
        //     template<class U>
        //     Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
        //         return awaitable;
        //     }
        //
        //     template<class U>
        //     Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
        //         return std::move(awaitable);
        //     }
        //
        //     template<class T>
        //     auto await_transform(CurrentActorShell<T>) noexcept {
        //         static_assert(std::derived_from<T, AsyncActorShell>);
        //
        //         struct Result final {
        //             BasePromise *promise;
        //             bool await_ready() noexcept { return true; }
        //             void await_suspend(coroutine_handle<>) noexcept {}
        //             T *await_resume() noexcept {
        //                 if constexpr (std::is_same_v<T, AsyncActorShell>) {
        //                     return promise->shell_;
        //                 }
        //                 return dynamic_cast<T *>(promise->shell_);
        //             }
        //         };
        //
        //         return Result{this};
        //     }
        //
        //     template<class Fn>
        //     requires std::invocable<Fn &, BasePromise *> && std::same_as<std::invoke_result_t<Fn &, BasePromise *>, void>
        //     auto await_transform(Fn func) {
        //         struct Result {
        //             Fn func;
        //             BasePromise *promise;
        //
        //             [[nodiscard]] bool await_ready() const noexcept {
        //                 return false;
        //             }
        //
        //             void await_suspend(coroutine_handle<>) {
        //                 std::invoke(func, promise);
        //             }
        //
        //             void await_resume() const noexcept {}
        //         };
        //
        //         return Result{
        //             .func = std::move(func),
        //             .promise = this
        //         };
        //     }
        //
        // public:
        //     AsyncActorShell *shell_;
        //     coroutine_handle<> continuation_;
        // };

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
            void return_value(U &&val) noexcept(std::is_nothrow_constructible_v<T, U&&>) requires std::is_convertible_v<U&&, T> {
                value_.template emplace<T>(std::forward<U>(val));
            }

            void unhandled_exception() noexcept {
                value_.template emplace<exception_ptr>(std::current_exception());
            }

            T & result() & {
                if (std::holds_alternative<exception_ptr>(value_)) [[unlikely]] {
                    std::rethrow_exception(std::get<exception_ptr>(value_));
                }
                assert(std::holds_alternative<T>(value_));
                return std::get<T>(value_);
            }

            T && result() && {
                if (std::holds_alternative<exception_ptr>(value_)) [[unlikely]] {
                    std::rethrow_exception(std::get<exception_ptr>(value_));
                }
                assert(std::holds_alternative<T>(value_));
                return std::move(std::get<T>(value_));
            }

        private:
            variant<std::monostate, T, exception_ptr> value_;
        };

        template<>
        class Promise<void> final : public BasePromise {
        public:
            auto final_suspend() noexcept {
                struct FinalAwaiter final {
                    bool await_ready() noexcept { return false; }
                    auto await_suspend(const coroutine_handle<Promise> coro) noexcept {
                        return coro.promise().continuation_;
                    }
                    void await_resume() noexcept {}
                };
                return FinalAwaiter{};
            }

            Awaitable<void> get_return_object() noexcept;

            inline void unhandled_exception() noexcept {
                exception_ = std::current_exception();
            }

            inline void return_void() noexcept {}

            inline void result() {
                if (exception_ != nullptr) [[unlikely]] {
                    std::rethrow_exception(exception_);
                }
            }

        private:
            exception_ptr exception_;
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

            auto await_resume()  {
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
                handle.promise().continuation_ = coro;
                handle.promise().shell_ = coro.promise().shell_;
                return handle;
            }

        public:
            coroutine_handle<Promise<T>> handle;
        };

        template<class T>
        class BaseAwaitable {

            friend class async::AsyncActorShell;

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

        // struct ACTOR_API DetachedCoroutine final {
        //     struct DetachedPromise final {
        //         AsyncActorShell *const shell;
        //
        //         DetachedPromise(AsyncActorShell *owner, Awaitable<void> &) noexcept;
        //
        //         struct InitialAwaiter final {
        //             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
        //             bool await_suspend(coroutine_handle<DetachedPromise> coro) noexcept;
        //             void await_resume() noexcept;
        //         };
        //
        //         struct FinalAwaiter final {
        //             [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
        //             void await_suspend(coroutine_handle<DetachedPromise> coro) noexcept;
        //             void await_resume() noexcept;
        //         };
        //
        //         InitialAwaiter initial_suspend() noexcept;
        //         FinalAwaiter final_suspend() noexcept;
        //
        //         void return_void() noexcept;
        //         void unhandled_exception() noexcept;
        //
        //         DetachedCoroutine get_return_object() noexcept;
        //     };
        //
        //     using promise_type = DetachedPromise;
        //
        //     coroutine_handle<DetachedPromise> handle;
        // };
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
        inline Awaitable<T> Promise<T>::get_return_object() noexcept {
            return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
        }

        inline Awaitable<> Promise<void>::get_return_object() noexcept {
            return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
        }
    }
}
