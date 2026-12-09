#pragma once

#include "actor/actor.export.h"

#include <cassert>
#include <concepts>
#include <coroutine>
#include <exception>
#include <functional>
#include <type_traits>
#include <utility>
#include <variant>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::coroutine_handle;

    template<class T>
    class Awaitable;

    class AsyncActorShell;

    namespace detail {

        using std::variant;
        using std::exception_ptr;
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

            constexpr suspend_always initial_suspend() noexcept { return {}; }
            constexpr auto final_suspend() noexcept;

            template<class V = T>
            void return_value(V &&val) noexcept(std::is_nothrow_constructible_v<T, V&&>) requires std::is_convertible_v<V&&, T> {
                value_.template emplace<T>(std::forward<V>(val));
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

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept {
                struct Result final {
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
                    constexpr void await_suspend(coroutine_handle<>) noexcept {}

                    constexpr U *await_resume() noexcept {
                        if constexpr (std::is_same_v<U, AsyncActorShell>) {
                            return promise->shell_;
                        } else {
                            return dynamic_cast<U *>(promise->shell_);
                        }
                    }
                };

                return Result{this};
            }

            template<class Func>
            requires std::invocable<Func &, Promise *> && std::same_as<std::invoke_result_t<Func &, Promise *>, void>
            auto await_transform(Func func) noexcept(std::is_nothrow_move_constructible_v<Func>) {
                struct Result final {
                    Func func;
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }

                    void await_suspend(coroutine_handle<>) {
                        std::invoke(func, promise);
                    }

                    void await_resume() noexcept {}
                };

                return Result{
                    .func = std::move(func),
                    .promise = this
                };
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            variant<std::monostate, T, exception_ptr> value_;
        };

        template<>
        class ACTOR_API Promise<void> final {

        public:
            struct FinalAwaiter final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                coroutine_handle<> await_suspend(coroutine_handle<Promise> h) noexcept {
                    return h.promise().continuation_;
                }
                constexpr void await_resume() noexcept {}
            };

            Promise() noexcept;

            DISABLE_COPY_MOVE(Promise)

            Awaitable<void> get_return_object() noexcept;

            constexpr suspend_always initial_suspend() noexcept { return {}; }
            constexpr FinalAwaiter final_suspend() noexcept { return {}; }

            void unhandled_exception() noexcept;
            constexpr void return_void() noexcept {}
            void result();

            template<class U>
            constexpr Awaitable<U> &await_transform(Awaitable<U> &awaitable) noexcept {
                return awaitable;
            }

            template<class U>
            constexpr Awaitable<U> &&await_transform(Awaitable<U> &&awaitable) noexcept {
                return std::move(awaitable);
            }

            template<class U>
            constexpr auto await_transform(CurrentAsyncActorShell<U>) noexcept {
                struct Result final {
                    Promise *promise;

                    [[nodiscard]] constexpr bool await_ready() const noexcept { return true; }
                    constexpr void await_suspend(coroutine_handle<>) noexcept {}

                    constexpr U *await_resume() noexcept {
                        if constexpr (std::is_same_v<U, AsyncActorShell>) {
                            return promise->shell_;
                        } else {
                            return dynamic_cast<U *>(promise->shell_);
                        }
                    }
                };

                return Result{this};
            }

        public:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;

        private:
            exception_ptr ex_;
        };
    }

    template<class T = void>
    class Awaitable final {

        friend class AsyncActorShell;

    public:
        using promise_type = detail::Promise<T>;

        struct Awaiter final {
            coroutine_handle<promise_type> handle;

            explicit Awaiter(coroutine_handle<promise_type> coro) noexcept
                : handle(coro) {
            }

            DISABLE_COPY_MOVE(Awaiter)

            ~Awaiter() {
                if (handle) {
                    handle.destroy();
                    handle = nullptr;
                }
            }

            [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }

            template<class PromiseType>
            auto await_suspend(coroutine_handle<PromiseType> h) noexcept {
                handle.promise().continuation_ = h;
                handle.promise().shell_ = h.promise().shell_;
                return handle;
            }

            auto await_resume() {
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
        };

        Awaitable() = delete;

        explicit Awaitable(coroutine_handle<promise_type> coro) noexcept
            : coro_(coro) {
        }

        ~Awaitable() {
            if (coro_) {
                coro_.destroy();
                coro_ = nullptr;
            }
        }

        DISABLE_COPY(Awaitable)

        Awaitable(Awaitable &&rhs) noexcept
            : coro_(std::exchange(rhs.coro_, nullptr)) {
        }

        Awaitable &operator=(Awaitable &&rhs) noexcept {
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
            return coro_ != nullptr ? coro_.promise().shell_ : nullptr;
        }

        auto operator co_await() noexcept {
            return Awaiter(std::exchange(coro_, nullptr));
        }

    private:
        coroutine_handle<promise_type> coro_;
    };

    namespace detail {
        template<class T>
        Promise<T>::Promise() noexcept
            : shell_(nullptr) {
        }

        template<class T>
        Awaitable<T> Promise<T>::get_return_object() noexcept {
            return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
        }

        template<class T>
        constexpr auto Promise<T>::final_suspend() noexcept {
            struct Result final {
                [[nodiscard]] constexpr bool await_ready() const noexcept { return false; }
                auto await_suspend(coroutine_handle<Promise> h) noexcept {
                    return h.promise().continuation_;
                }
                constexpr void await_resume() noexcept {}
            };

            return Result{};
        }
    }
}
