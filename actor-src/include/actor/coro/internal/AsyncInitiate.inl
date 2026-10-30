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
    CoroutineActorShell *CompletionHandle<R>::GetActorShell() const noexcept {
        return shell_;
    }

    template<class R>
    int64_t CompletionHandle<R>::GetFrameKey() const noexcept {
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

    template<class R, class F, class... Args>
    void detail::AwaitableFrameBase::Initiate(F &init, Args &... args) {
        CoroutineActorShell *shell = thread_->shell_;

        // 先登记再发起：发起函数内同步完成时 Dispatch 能找到该帧
        const int64_t key = shell->key_alloc_.AcquireID();
        [[maybe_unused]] const auto [iter, inserted] = shell->frames_.try_emplace(key, this);
        assert(inserted);

        try {
            std::invoke(std::move(init), CompletionHandle<R>{shell, key}, std::move(args)...);
        } catch (...) {
            // 发起失败：撤销登记后异常交给协程的 unhandled_exception，经 final_suspend 回到调用方重新抛出。
            // 若发起函数已同步完成，登记已由 Dispatch 移除并回收，这里不能重复回收
            if (const auto it = shell->frames_.find(key); it != shell->frames_.end() && it->second == this) {
                shell->frames_.erase(it);
                shell->key_alloc_.RecycleID(key);
            }
            throw;
        }
    }

    template<class RetType, class Func, class... Args>
    requires std::invocable<Func, CompletionHandle<RetType>, Args...>
    Awaitable<RetType> AsyncInitiate(Func init, Args... args) {
        // 参数由当前协程帧按值持有，内部仅引用，实际发起时再移动。
        co_await [&](detail::AwaitableFrameBase *frame) {
            frame->Initiate<RetType>(init, args...);
        };

        std::unreachable();
    }
}
