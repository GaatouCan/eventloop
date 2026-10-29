#pragma once

#include "actor/actor.export.h"

#include <cstdint>
#include <common/noncopy.h>

namespace uranus::actor {

    class CoroutineActorShell;

    namespace detail {
        class AwaitableFrameBase;

        template<class R, class F>
        class InitiateOperation;
    }

    template<class T>
    class Awaitable;

    /**
     * 一条协程调用链（对应 asio 的 awaitable_thread），由 CoroutineActorShell 注册并持有。
     * 帧切换不使用对称转移，而是由 Pump 循环恢复栈顶帧，避免 MSVC Debug 下无尾调用导致栈增长。
     * 只在所属 shell 的执行上下文内使用，不需要加锁。
     *
     * 注意：本头文件不能 include Awaitbale.h，否则会与 Awaitable.inl 形成循环包含。
     */
    class ACTOR_API AwaitableThread final {

        friend class detail::AwaitableFrameBase;
        friend class CoroutineActorShell;

        template<class>
        friend class Awaitable;

        template<class, class>
        friend class detail::InitiateOperation;

    public:
        AwaitableThread(CoroutineActorShell *shell, int64_t id, Awaitable<void> &&entry);
        ~AwaitableThread();

        DISABLE_COPY_MOVE(AwaitableThread)

        [[nodiscard]] int64_t GetThreadID() const;

        /** 持续恢复栈顶帧，直到整条调用链执行完毕，或栈顶停在 AsyncInitiate 上等待 Dispatch 唤醒 */
        void Pump();

        [[nodiscard]] bool IsFinished() const;

    private:
        CoroutineActorShell *const shell_;
        const int64_t id_;

        /** 入口帧，销毁它会级联销毁整条调用栈 */
        detail::AwaitableFrameBase *bottom_;
        /** 当前应被恢复的帧，为空表示入口帧已执行完毕 */
        detail::AwaitableFrameBase *top_;

        /** Pump 执行期间为真；此时 Dispatch 只弹出帧，由外层 Pump 继续推进，避免嵌套 Pump 与提前注销 */
        bool pumping_;
    };
}
