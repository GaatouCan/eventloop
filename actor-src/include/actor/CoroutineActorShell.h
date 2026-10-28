#pragma once

#include "actor/AbstractActorShell.h"

#include <concepts>
#include <coroutine>
#include <system_error>
#include <tuple>
#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>


namespace uranus::actor {

    using absl::flat_hash_map;
    using absl::flat_hash_set;

    /**
     * 挂起协程的类型擦除接口，由 ActorAwaitable 实现。
     * CoroutineActorShell 只通过它把 Envelope 或取消错误码交给等待方，不关心具体返回类型。
     */
    class ACTOR_API CoroutineAwaiter {

    public:
        CoroutineAwaiter();
        virtual ~CoroutineAwaiter();

        DISABLE_COPY_MOVE(CoroutineAwaiter)

        /** 对应 Envelope 到达，恢复协程之前调用，负责拆包写入结果 */
        virtual void OnComplete(Envelope &&evl) = 0;

        /** 被取消，恢复协程之前调用，负责写入错误码 */
        virtual void OnCancel(std::error_code ec) = 0;
    };

    /**
     * 只负责协程的注册与恢复：为每个挂起点分配唯一 id，Envelope 到达后按 id 恢复。
     * 定时器、rpc 等具体语义由 ActorTimer / ActorSession 等类实现。
     *
     * id 回收规则：只在对应 Envelope 到达时回收；取消或释放后 id 进入 cancelled_，
     * 直到迟到的 Envelope 到达才回收，避免 id 被复用后迟到的 Envelope 恢复错误的协程（ABA）。
     * 因此取消一个永远不会回包的 rpc 会让该 id 永久占用。
     *
     * 所有接口只能在本 shell 的执行上下文中调用（与 HandleExecutable 串行）。
     */
    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

        struct PendingCoroutine final {
            const void *owner = nullptr;
            std::coroutine_handle<> handle;
            CoroutineAwaiter *awaiter = nullptr;
        };

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        /** 析构前必须已经 Dispose：仍挂起的等待体会在之后访问本 shell */
        ~CoroutineActorShell() override;

        /** 登记挂起的协程并返回其唯一 id；owner 用于按发起者批量取消 */
        int64_t RegisterCoroutine(const void *owner, std::coroutine_handle<> handle, CoroutineAwaiter *awaiter);

        /**
         * 按 id 恢复协程；返回 false 表示该 id 不属于协程（交给 pipeline 处理）。
         * 已取消 id 的迟到 Envelope 在这里被吞掉并回收 id。
         */
        bool ResumeCoroutine(int64_t id, Envelope &&evl);

        /**
         * 以 ec 立即恢复 owner 发起的所有挂起协程（owner 为 nullptr 时取消全部），返回取消数量。
         * 恢复是同步的，被恢复的协程会在本调用返回前运行到下一个挂起点。
         */
        size_t CancelCoroutine(const void *owner, std::error_code ec);

        /** 协程帧被销毁时由等待方调用：只移除登记，不恢复协程 */
        void ReleaseCoroutine(int64_t id);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, PendingCoroutine> pending_;
        flat_hash_set<int64_t> cancelled_;
    };

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    class ActorAwaitable;

    /**
     * co_await 的等待体，返回类型由签名决定：void(Args...) 恢复后得到 std::tuple<Args...>，
     * 可直接结构化绑定。Args 中必须恰好有一个 std::error_code，取消时其余参数为默认值。
     *
     * Launcher 在协程挂起、拿到 id 后发起异步操作（ExpireAfter / SendRequest 等）；
     * Unpacker 把到达的 Envelope 拆成返回值。
     */
    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    class ActorAwaitable<void(Args...)> final : public CoroutineAwaiter {

    public:
        using ResultType = std::tuple<Args...>;
        using Launcher = AnyInvocable<void(int64_t)>;
        using Unpacker = AnyInvocable<ResultType(Envelope &&)>;

        ActorAwaitable(CoroutineActorShell *shell, const void *owner, Launcher &&launcher, Unpacker &&unpacker);
        ~ActorAwaitable() override;

        DISABLE_COPY_MOVE(ActorAwaitable)

        [[nodiscard]] bool await_ready() const noexcept;
        void await_suspend(std::coroutine_handle<> handle);
        ResultType await_resume();

        void OnComplete(Envelope &&evl) override;
        void OnCancel(std::error_code ec) override;

    private:
        CoroutineActorShell * const shell_;
        const void * const owner_;

        Launcher launcher_;
        Unpacker unpacker_;

        /** 已登记且尚未完成/取消时有效，-1 表示未登记 */
        int64_t id_;
        ResultType result_;
    };
}

#include "actor/internal/ActorAwaitable.inl"
