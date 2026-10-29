#pragma once

#include "actor/coro/AsyncInitiate.h"

#include <cassert>
#include <functional>
#include <utility>

namespace uranus::actor {
    template<class R>
    CompletionHandle<R>::CompletionHandle(CoroutineActorShell *shell, const int64_t key) noexcept
        : shell_(shell),
          key_(key) {
    }

    template<class R>
    CoroutineActorShell *CompletionHandle<R>::GetShell() const noexcept {
        return shell_;
    }

    template<class R>
    int64_t CompletionHandle<R>::GetKey() const noexcept {
        return key_;
    }

    template<class R>
    void CompletionHandle<R>::Complete() const requires std::is_void_v<R> {
        shell_->Dispatch(key_);
    }

    template<class R>
    template<class U>
    requires (!std::is_void_v<R> && std::constructible_from<R, U>)
    void CompletionHandle<R>::Complete(U &&value) const {
        shell_->Dispatch(key_, R(std::forward<U>(value)));
    }

    template<class R, class F>
    detail::InitiateOperation<R, F>::InitiateOperation(F &&init)
        : init_(std::move(init)) {
    }

    template<class R, class F>
    bool detail::InitiateOperation<R, F>::await_ready() const noexcept {
        return false;
    }

    template<class R, class F>
    template<class U>
    void detail::InitiateOperation<R, F>::await_suspend(coroutine_handle<AwaitableFrame<U> > caller) {
        static_assert(std::same_as<U, R>, "InitiateOperation must be awaited inside AsyncInitiate");

        AwaitableFrameBase *frame = &caller.promise();
        CoroutineActorShell *shell = frame->thread_->shell_;

        // 先登记再发起：发起函数内同步完成时 Dispatch 能找到该帧
        const int64_t key = shell->key_alloc_.AcquireID();
        [[maybe_unused]] const auto [iter, inserted] = shell->frames_.try_emplace(key, frame);
        assert(inserted);

        try {
            std::invoke(init_, CompletionHandle<R>{shell, key});
        } catch (...) {
            // 发起失败：撤销登记后异常交给协程的 unhandled_exception，经 final_suspend 回到调用方重新抛出。
            // 若发起函数已同步完成，登记已由 Dispatch 移除并回收，这里不能重复回收
            if (const auto it = shell->frames_.find(key); it != shell->frames_.end() && it->second == frame) {
                shell->frames_.erase(it);
                shell->key_alloc_.RecycleID(key);
            }
            throw;
        }
    }

    template<class R, class F>
    void detail::InitiateOperation<R, F>::await_resume() const noexcept {
    }

    template<class R, class F>
    requires std::invocable<F &, CompletionHandle<R> >
    Awaitable<R> AsyncInitiate(F init) {
        co_await detail::InitiateOperation<R, F>{std::move(init)};

        // 帧总是被 Dispatch 弹出后由调用方销毁，不会执行到这里
        std::unreachable();
    }
}
