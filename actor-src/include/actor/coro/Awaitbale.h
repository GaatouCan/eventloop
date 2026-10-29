#pragma once

#include <coroutine>
#include <new>

#include <common/noncopy.h>

namespace uranus::actor {
    using std::coroutine_handle;

    template<class T>
    class Awaitable;

    namespace detail {
        template<typename T>
        class AwaitablePromise final {
        public:
            AwaitablePromise() noexcept;
            ~AwaitablePromise();

            Awaitable<T> get_return_object() noexcept;

            auto initial_suspend() noexcept {
                return std::suspend_always();
            }

            auto final_suspend() noexcept {
                // TODO
            }

            void unhandled_exception() noexcept {
                // TODO
            }

            void return_void() noexcept {
            }

            T get() {
                return std::move(*std::launder(static_cast<T *>(static_cast<void *>(result_))));
            }

        private:
            alignas(T) unsigned char result_[sizeof(T)];
            bool has_result_;
        };
    }

    template<class T>
    class Awaitable final {
    public:
        explicit Awaitable(detail::AwaitablePromise<T> *promise);

        DISABLE_COPY(Awaitable)

        [[nodiscard]] bool await_ready() const noexcept;
        void await_suspend(coroutine_handle<detail::AwaitablePromise<T> > handle) const noexcept;
        T await_resume() const noexcept;

    private:
        detail::AwaitablePromise<T> *promise_;
    };

    template<typename T>
    detail::AwaitablePromise<T>::AwaitablePromise() noexcept
        : result_(),
          has_result_(false) {
    }

    template<typename T>
    detail::AwaitablePromise<T>::~AwaitablePromise() {
        if (has_result_) {
            std::launder(static_cast<T *>(static_cast<void *>(result_)))->~T();
        }
    }

    template<typename T>
    Awaitable<T> detail::AwaitablePromise<T>::get_return_object() noexcept {
        return Awaitable<T>{this};
    }

    template<class T>
    Awaitable<T>::Awaitable(detail::AwaitablePromise<T> *promise)
        : promise_(promise) {
    }

    template<class T>
    bool Awaitable<T>::await_ready() const noexcept {
        return false;
    }

    template<class T>
    void Awaitable<T>::await_suspend(coroutine_handle<detail::AwaitablePromise<T>> handle) const noexcept {
        auto *p = &handle.promise();
    }

    template<class T>
    T Awaitable<T>::await_resume() const noexcept {
        return promise_->get();
    }
}
