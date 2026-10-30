#pragma once

#include "actor/CoroutineActorShell.h"

#include <concepts>
#include <type_traits>

namespace uranus::actor {

    /**
     * 交给发起函数的完成句柄（对应 asio 的 completion handler），只携带 shell 分配的 key。
     * 可拷贝保存，完成时调用 Complete，或由上层以 GetKey() 调用 CoroutineActorShell::Dispatch。
     * 每个 key 只能完成一次，之后 key 会被回收复用。
     */
    template<class R>
    class CompletionHandle final {

        friend class detail::AwaitableFrameBase;

    public:
        [[nodiscard]] CoroutineActorShell *GetActorShell() const noexcept;
        [[nodiscard]] int64_t GetFrameKey() const noexcept;

        void Complete() const requires std::is_void_v<R>;

        // 先构造出 R 再分发，避免实参类型与帧类型不一致导致 Dispatch 匹配失败
        template<class U>
        requires (!std::is_void_v<R> && std::constructible_from<R, U>)
        void Complete(U &&value) const;

    private:
        CompletionHandle(CoroutineActorShell *shell, int64_t key) noexcept;

        CoroutineActorShell *shell_;
        int64_t key_;
    };

    /**
     * 发起一次异步操作并挂起当前协程，直到对应的 CompletionHandle 被完成。
     * init 以 (CompletionHandle<R>, args...) 为参数，只应执行立即返回的非协程操作。
     * init 和 args 按值保存在协程帧中，发起时移动给 init，不需要传入 token。
     * 左值参数会被复制，只能移动的参数需显式 std::move；需要引用语义时使用 std::ref。
     */
    template<class RetType, class Func, class... Args>
    requires std::invocable<Func, CompletionHandle<RetType>, Args...>
    Awaitable<RetType> AsyncInitiate(Func init, Args && ...args);
}

#include "actor/coro/internal/AsyncInitiate.inl"
