#pragma once

#include "actor/coro/AwaitableThread.h"

#include <cassert>
#include <utility>

namespace uranus::actor {
    template<class T>
    auto detail::AwaitableFrameBase::await_transform(CurrentCoroutine<T>) noexcept {
        static_assert(std::derived_from<T, CoroutineActorShell>);

        struct Result {
            AwaitableFrameBase *frame;

            [[nodiscard]] bool await_ready() const noexcept {
                return true;
            }

            void await_suspend(coroutine_handle<>) noexcept {}

            T *await_resume() const noexcept {
                return dynamic_cast<T *>(frame->thread_->shell_);
            }
        };

        return Result{this};
    }

    template<class T>
    detail::AwaitableFrame<T>::AwaitableFrame()
        : result_() {
    }

    template<class T>
    Awaitable<T> detail::AwaitableFrame<T>::get_return_object() noexcept {
        const auto handle = coroutine_handle<AwaitableFrame>::from_promise(*this);
        coro_ = handle;
        return Awaitable<T>{this};
    }

    template<class T>
    template<class U>
    void detail::AwaitableFrame<T>::return_value(U &&value) {
        result_.emplace(std::forward<U>(value));
    }

    template<class T>
    T detail::AwaitableFrame<T>::Get() {
        if (exception_)
            std::rethrow_exception(exception_);

        return std::move(*result_);
    }

    inline Awaitable<void> detail::AwaitableFrame<void>::get_return_object() noexcept {
        const auto handle = coroutine_handle<AwaitableFrame>::from_promise(*this);
        coro_ = handle;
        return Awaitable<void>{this};
    }

    inline void detail::AwaitableFrame<void>::Get() {
        if (exception_)
            std::rethrow_exception(exception_);
    }

    template<class T>
    Awaitable<T>::Awaitable(detail::AwaitableFrame<T> *frame) noexcept
        : frame_(frame) {
    }

    template<class T>
    Awaitable<T>::Awaitable(Awaitable &&other) noexcept
        : frame_(std::exchange(other.frame_, nullptr)) {
    }

    template<class T>
    Awaitable<T> &Awaitable<T>::operator=(Awaitable &&other) noexcept {
        if (this != &other) {
            if (frame_)
                frame_->coro_.destroy();

            frame_ = std::exchange(other.frame_, nullptr);
        }
        return *this;
    }

    template<class T>
    Awaitable<T>::~Awaitable() {
        // 父帧销毁时会连带析构 co_await 中的临时 Awaitable，从而逐层销毁整条调用栈
        if (frame_)
            frame_->coro_.destroy();
    }

    template<class T>
    bool Awaitable<T>::await_ready() const noexcept {
        return false;
    }

    template<class T>
    template<class U>
    void Awaitable<T>::await_suspend(coroutine_handle<detail::AwaitableFrame<U> > caller) noexcept {
        assert(frame_ && !frame_->coro_.done());

        detail::AwaitableFrameBase &parent = caller.promise();
        detail::AwaitableFrameBase &callee = *frame_;

        assert(parent.thread_ != nullptr);

        // 压入子帧，返回后由 Pump 恢复新的栈顶
        callee.thread_ = parent.thread_;
        callee.caller_ = &parent;
        parent.thread_->top_ = &callee;
    }

    template<class T>
    T Awaitable<T>::await_resume() {
        return frame_->Get();
    }
}
