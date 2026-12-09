#pragma once

#include <cassert>
#include <exception>
#include <functional>
#include <utility>

namespace uranus::actor::async::detail {
    template<class T>
    Promise<T>::Promise() noexcept
        : shell_(nullptr) {
    }

    template<class T>
    Awaitable<T> Promise<T>::get_return_object() noexcept {
        return Awaitable<T>{coroutine_handle<Promise>::from_promise(*this)};
    }

    template<class T>
    constexpr suspend_always Promise<T>::initial_suspend() noexcept {
        return {};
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

    template<class T>
    template<class V>
    void Promise<T>::return_value(V &&val) noexcept(std::is_nothrow_constructible_v<T, V&&>) requires std::is_convertible_v<V&&, T> {
        value_.template emplace<T>(std::forward<V>(val));
    }

    template<class T>
    void Promise<T>::unhandled_exception() noexcept {
        shell_->pipeline()->fireException(std::current_exception());
    }

    template<class T>
    T & Promise<T>::result() & {
        assert(std::holds_alternative<T>(value_));
        return std::get<T>(value_);
    }

    template<class T>
    T && Promise<T>::result() && {
        assert(std::holds_alternative<T>(value_));
        return std::move(std::get<T>(value_));
    }

    template<class T>
    template<class U>
    constexpr Awaitable<U> &Promise<T>::await_transform(Awaitable<U> &awaitable) noexcept {
        return awaitable;
    }

    template<class T>
    template<class U>
    constexpr Awaitable<U> &&Promise<T>::await_transform(Awaitable<U> &&awaitable) noexcept {
        return std::move(awaitable);
    }

    template<class T>
    template<class U>
    constexpr auto Promise<T>::await_transform(CurrentAsyncActorShell<U>) noexcept {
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

    template<class T>
    template<class Func>
    auto Promise<T>::await_transform(Func func) noexcept(std::is_nothrow_move_constructible_v<Func>)
    requires std::invocable<Func &, Promise *> && std::same_as<std::invoke_result_t<Func &, Promise *>, void> {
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

    constexpr bool Promise<void>::FinalAwaiter::await_ready() const noexcept {
        return false;
    }

    inline coroutine_handle<> Promise<void>::FinalAwaiter::await_suspend(coroutine_handle<Promise> h) noexcept {
        return h.promise().continuation_;
    }

    constexpr void Promise<void>::FinalAwaiter::await_resume() noexcept {
    }

    constexpr suspend_always Promise<void>::initial_suspend() noexcept {
        return {};
    }

    constexpr Promise<void>::FinalAwaiter Promise<void>::final_suspend() noexcept {
        return {};
    }

    inline void Promise<void>::unhandled_exception() noexcept {
        shell_->pipeline()->fireException(std::current_exception());
    }

    constexpr void Promise<void>::return_void() noexcept {
    }

    template<class U>
    constexpr Awaitable<U> &Promise<void>::await_transform(Awaitable<U> &awaitable) noexcept {
        return awaitable;
    }

    template<class U>
    constexpr Awaitable<U> &&Promise<void>::await_transform(Awaitable<U> &&awaitable) noexcept {
        return std::move(awaitable);
    }

    template<class U>
    constexpr auto Promise<void>::await_transform(CurrentAsyncActorShell<U>) noexcept {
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
}

namespace uranus::actor::async {
    template<class T>
    Awaitable<T>::Awaiter::Awaiter(coroutine_handle<promise_type> coro) noexcept
        : handle(coro) {
    }

    template<class T>
    Awaitable<T>::Awaiter::~Awaiter() {
        if (handle) {
            handle.destroy();
            handle = nullptr;
        }
    }

    template<class T>
    constexpr bool Awaitable<T>::Awaiter::await_ready() const noexcept {
        return false;
    }

    template<class T>
    template<class PromiseType>
    auto Awaitable<T>::Awaiter::await_suspend(coroutine_handle<PromiseType> h) noexcept {
        handle.promise().continuation_ = h;
        handle.promise().shell_ = h.promise().shell_;
        return handle;
    }

    template<class T>
    auto Awaitable<T>::Awaiter::await_resume() {
        if constexpr (std::is_void_v<T>) {
            handle.destroy();
            handle = nullptr;
        } else {
            auto res = std::move(handle.promise()).result();
            handle.destroy();
            handle = nullptr;
            return res;
        }
    }

    template<class T>
    Awaitable<T>::Awaitable(coroutine_handle<promise_type> coro) noexcept
        : coro_(coro) {
    }

    template<class T>
    Awaitable<T>::~Awaitable() {
        if (coro_) {
            coro_.destroy();
            coro_ = nullptr;
        }
    }

    template<class T>
    Awaitable<T>::Awaitable(Awaitable &&rhs) noexcept
        : coro_(std::exchange(rhs.coro_, nullptr)) {
    }

    template<class T>
    Awaitable<T> &Awaitable<T>::operator=(Awaitable &&rhs) noexcept {
        if (this != &rhs) {
            if (coro_) {
                coro_.destroy();
                coro_ = nullptr;
            }
            coro_ = std::exchange(rhs.coro_, nullptr);
        }
        return *this;
    }

    template<class T>
    AsyncActorShell *Awaitable<T>::shell() const noexcept {
        return coro_ != nullptr ? coro_.promise().shell_ : nullptr;
    }

    template<class T>
    auto Awaitable<T>::operator co_await() noexcept {
        return Awaiter(std::exchange(coro_, nullptr));
    }
}
