#pragma once

#include "actor/CoroutineActorShell.h"

namespace uranus::actor {

    /**
     * 协程定时器：co_await AsyncWait / AsyncWaitUntil 得到 [tick, error_code]。
     * tick 为到期时事件循环的当前 tick；Cancel 或析构时以 operation_canceled 立即恢复本定时器上的所有等待。
     */
    class ACTOR_API ActorTimer final {

    public:
        using WaitSignature = void(uint32_t, std::error_code);
        using WaitAwaitable = ActorAwaitable<WaitSignature>;

        explicit ActorTimer(CoroutineActorShell *shell);
        ~ActorTimer();

        DISABLE_COPY_MOVE(ActorTimer)

        /** 等待 tick 个时间刻度，tick <= 0 时在下一轮投递中恢复 */
        [[nodiscard]] WaitAwaitable AsyncWait(int64_t tick);

        /** 等待到绝对 tick，已过期时在下一轮投递中恢复 */
        [[nodiscard]] WaitAwaitable AsyncWaitUntil(int64_t tick);

        /** 取消本定时器上所有等待，返回被取消的数量 */
        size_t Cancel();

    private:
        CoroutineActorShell * const shell_;
    };
}
