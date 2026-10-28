#pragma once

#include "actor/CoroutineActorShell.h"

namespace uranus::actor {

    /**
     * 协程 rpc：co_await RemoteCall 得到 [pkg, error_code]。
     * sess id 即 shell 分配的协程 id，对端以同一 sess 回 kResponse 时恢复。
     * 本类不做超时；Cancel 或析构时以 operation_canceled 立即恢复本会话上的所有等待，
     * 被取消请求的 sess id 要等迟到的回包到达才回收，对端不回包则永久占用。
     */
    class ACTOR_API ActorSession final {

    public:
        using CallSignature = void(PackageUnique, std::error_code);
        using CallAwaitable = ActorAwaitable<CallSignature>;

        explicit ActorSession(CoroutineActorShell *shell);
        ~ActorSession();

        DISABLE_COPY_MOVE(ActorSession)

        [[nodiscard]] CallAwaitable RemoteCall(int flag, int64_t target, PackageUnique &&pkg);

        /** 取消本会话上所有等待中的调用，返回被取消的数量 */
        size_t Cancel();

    private:
        CoroutineActorShell * const shell_;
    };
}
