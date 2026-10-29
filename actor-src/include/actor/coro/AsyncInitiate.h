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

        template<class, class>
        friend class detail::InitiateOperation;

    public:
        [[nodiscard]] CoroutineActorShell *GetShell() const noexcept;
        [[nodiscard]] int64_t GetKey() const noexcept;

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

    namespace detail {
        /**
         * AsyncInitiate 叶子协程内部 co_await 的挂起操作（对应 asio 的 async_initiate 发起阶段）。
         * await_suspend 中先分配 key 并登记当前帧，再调用发起函数，因此发起函数内同步完成也是安全的。
         */
        template<class R, class F>
        class InitiateOperation final {
        public:
            explicit InitiateOperation(F &&init);

            DISABLE_COPY_MOVE(InitiateOperation)

            [[nodiscard]] bool await_ready() const noexcept;

            template<class U>
            void await_suspend(coroutine_handle<AwaitableFrame<U> > caller);

            // 帧被 Dispatch 直接弹出，不会再恢复，因此永远不会被调用
            void await_resume() const noexcept;

        private:
            F init_;
        };
    }

    /**
     * 发起一次异步操作并挂起当前协程，直到对应的 CompletionHandle 被完成。
     * init 以 CompletionHandle<R> 为参数，只应执行立即返回的非协程操作（如 ExpireAfter、发送请求），
     * 按值保存在协程帧中，可安全地从普通函数 return AsyncInitiate<R>(lambda)。
     */
    template<class R, class F>
    requires std::invocable<F &, CompletionHandle<R> >
    Awaitable<R> AsyncInitiate(F init);
}

#include "actor/coro/internal/AsyncInitiate.inl"
