#pragma once

#include "actor/actor.export.h"

#include <cassert>
#include <coroutine>
#include <optional>
#include <utility>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::suspend_always;
    using std::suspend_never;
    using std::coroutine_handle;
    using std::optional;

    class AsyncActorShell;

    template<class T>
    class Awaitable;

    namespace detail {
        class ACTOR_API BasePromise {

        public:
            BasePromise();

            DISABLE_COPY(BasePromise);

            BasePromise(BasePromise &&rhs) noexcept;
            BasePromise &operator=(BasePromise &&rhs) noexcept;

            suspend_always initial_suspend() noexcept;
            void unhandled_exception() noexcept;

        protected:
            AsyncActorShell *shell_;
            coroutine_handle<> continuation_;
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
            void return_value(U &&val);

            T & get() &;
            T && get() &&;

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
            void return_void() noexcept;
        };

        template<class T>
        class BaseAwaiter {

        public:
            BaseAwaiter() = delete;

            explicit BaseAwaiter(coroutine_handle<Promise<T>> coro);
            ~BaseAwaiter();

            DISABLE_COPY(BaseAwaiter)

            BaseAwaiter(BaseAwaiter &&rhs) noexcept;
            BaseAwaiter &operator=(BaseAwaiter &&rhs) noexcept;

            bool async_ready() const noexcept {
                return false;
            }

            auto await_resume() noexcept {
                if constexpr (std::is_void_v<T>) {
                    handle_.promise().get();
                    handle_.destroy();
                    handle_ = nullptr;
                } else {
                    auto res = std::move(handle_.promise()).get();
                    handle_.destroy();
                    handle_ = nullptr;
                    return res;
                }
            }

        private:
            coroutine_handle<Promise<T>> handle_;
        };

        template<class T>
        class BaseAwaitable {
        public:
            using promise_type = Promise<T>;
        };
    }

    template<class T>
    class Awaitable final : public detail::BaseAwaitable<T> {
    };

    namespace detail {
        template<class T>
        Awaitable<T> Promise<T>::get_return_object() noexcept {
            return Awaitable<T>{};
        }

        template<class T>
        template<class U>
        void Promise<T>::return_value(U &&val) {
            value_.emplace(std::forward<U>(val));
        }

        template<class T>
        T & Promise<T>::get() & {
            assert(value_);
            return *value_;
        }

        template<class T>
        T && Promise<T>::get() && {
            assert(value_);
            return std::move(*value_);
        }

        inline Awaitable<void> Promise<void>::get_return_object() noexcept {
            // TODO:
        }

        inline void Promise<void>::return_void() noexcept {}

        template<class T>
        BaseAwaiter<T>::BaseAwaiter(coroutine_handle<Promise<T>> coro)
            : handle_(coro) {
        }

        template<class T>
        BaseAwaiter<T>::~BaseAwaiter() {
            if (handle_) {
                handle_.destroy();
            }
        }

        template<class T>
        BaseAwaiter<T>::BaseAwaiter(BaseAwaiter &&rhs) noexcept
            : handle_(std::exchange(rhs.handle_, nullptr)) {
        }

        template<class T>
        BaseAwaiter<T> &BaseAwaiter<T>::operator=(BaseAwaiter &&rhs) noexcept {
            std::swap(handle_, rhs.handle_);
            return *this;
        }
    }
}
