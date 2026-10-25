#pragma once

#include "AbstractActorShell.h"
#include "ActorTask.h"
#include "CoroutineResult.h"

#include <vector>
#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>
#include <common/noncopy.h>


namespace uranus::actor {

    using absl::flat_hash_set;

    /**
     * 带 C++20 协程支持的 ActorShell，协程为可选功能（如接入自带协程的脚本语言则直接继承 AbstractActorShell）。
     *
     * 协程只在本 shell 所属的 executor 上发起、挂起和唤醒，全程单线程，无需加锁。
     * timer id 与 rpc 的 sess id 共用同一个分配器；为避免 ABA，一个 id 只有在
     * 对应的 Envelope 已经处理、且等待它的 awaiter 已经析构之后才回收：
     *  - 取消的 timer 立即以 kCancelled 唤醒等待者，id 等 kTimer Envelope 到达后回收；
     *  - 超时的 rpc 立即以 kTimeout 唤醒等待者，sess id 等迟到的 kResponse 到达后回收，
     *    对端永不回包时该 sess id 不会回收。
     */
    template<ActorType Type, ActorShellHandlerType Handler>
    class CoroutineActorShell : public AbstractActorShell<Type, Handler> {

        using Super = AbstractActorShell<Type, Handler>;

        struct TimerNode {
            /** 挂起中的等待协程 */
            coroutine_handle<> handle;
            /** 挂起中的 awaiter 结果地址 */
            TimerResult *out = nullptr;
            /** 结果早于 co_await 产生时暂存于此 */
            TimerResult result;
            /** rpc 超时 timer 关联的 sess id，普通 timer 为 -1 */
            int64_t sess = -1;
            /** 结果已产生（到期、取消或终止） */
            bool finished = false;
            /** 对应的 kTimer Envelope 已处理 */
            bool arrived = false;
            /** awaiter 已析构（rpc 超时 timer 没有 awaiter，创建即为 true） */
            bool consumed = false;
        };

        struct SessionNode {
            coroutine_handle<> handle;
            RequestResult *out = nullptr;
            RequestResult result;
            /** 关联的超时 timer id，无超时或已失效为 -1 */
            int64_t timer = -1;
            /** 结果已产生（收到回包、超时或终止） */
            bool finished = false;
            /** 对应的 kResponse Envelope 已处理 */
            bool arrived = false;
            /** awaiter 已析构 */
            bool consumed = false;
        };

    public:
        class TimerAwaiter final {

            friend class CoroutineActorShell;

            TimerAwaiter(CoroutineActorShell *shell, int64_t id);

        public:
            ~TimerAwaiter();

            DISABLE_COPY_MOVE(TimerAwaiter)

            /** 用于 CancelTimer；shell 已终止时为 -1 */
            [[nodiscard]] int64_t GetID() const;

            [[nodiscard]] bool await_ready();
            void await_suspend(coroutine_handle<> handle);
            TimerResult await_resume();

        private:
            CoroutineActorShell *const shell_;
            const int64_t id_;
            TimerResult result_;
        };

        class RequestAwaiter final {

            friend class CoroutineActorShell;

            RequestAwaiter(CoroutineActorShell *shell, int64_t sess);

        public:
            ~RequestAwaiter();

            DISABLE_COPY_MOVE(RequestAwaiter)

            /** shell 已终止时为 -1 */
            [[nodiscard]] int64_t GetSession() const;

            [[nodiscard]] bool await_ready();
            void await_suspend(coroutine_handle<> handle);
            RequestResult await_resume();

        private:
            CoroutineActorShell *const shell_;
            const int64_t sess_;
            RequestResult result_;
        };

        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        /** 托管根协程并立即运行到第一次挂起；shell 已终止时直接丢弃 */
        void Spawn(ActorTask<> &&task);

        /**
         * 同上，直接接收返回 ActorTask<> 的可调用对象（如带捕获的 lambda），由 shell 负责保活。
         * 不要自行调用 lambda 后再把返回的 task 交给 Spawn：捕获存放在 lambda 对象而非协程帧中，
         * lambda 临时对象析构后协程访问捕获即悬垂。
         */
        template<class Func>
        requires std::invocable<std::decay_t<Func> &>
              && std::same_as<std::invoke_result_t<std::decay_t<Func> &>, ActorTask<>>
        void Spawn(Func &&func);

        /** 立即分配 timer id 并注册，tick 为相对 EventLoop tick 数 */
        [[nodiscard]] TimerAwaiter CreateTimer(int64_t tick);
        /** 同 CreateTimer，tick 为绝对 EventLoop tick */
        [[nodiscard]] TimerAwaiter CreateTimerAt(int64_t tick);

        /** 以 kCancelled 立即（内联）唤醒等待者；已结束或未知的 id 忽略 */
        void CancelTimer(int64_t tid);

        /** 分配 sess id 并发出请求；timeout 为 tick 数，<= 0 表示不超时 */
        [[nodiscard]] RequestAwaiter Request(int flag, int64_t target, PackageUnique &&pkg, int64_t timeout);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        static void OnRootDone(void *ctx, coroutine_handle<> handle, exception_ptr error);

        IdentAllocator<int64_t, false> ident_;

        flat_hash_map<int64_t, TimerNode> timers_;
        flat_hash_map<int64_t, SessionNode> sessions_;

        /** 托管中的根协程帧地址 */
        flat_hash_set<void *> roots_;

        bool terminated_;
    };

#pragma region TimerAwaiter

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::TimerAwaiter::TimerAwaiter(CoroutineActorShell *shell, const int64_t id)
        : shell_(shell),
          id_(id),
          result_{.tick = -1, .ec = make_error_code(CoroutineErrc::kTerminated)} {
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::TimerAwaiter::~TimerAwaiter() {
        const auto iter = shell_->timers_.find(id_);
        if (iter == shell_->timers_.end())
            return;

        auto &node = iter->second;
        node.consumed = true;
        node.handle = nullptr;
        node.out = nullptr;

        if (node.arrived) {
            shell_->timers_.erase(iter);
            shell_->ident_.RecycleID(id_);
        }
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    int64_t CoroutineActorShell<Type, Handler>::TimerAwaiter::GetID() const {
        return id_;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    bool CoroutineActorShell<Type, Handler>::TimerAwaiter::await_ready() {
        // 节点不存在只可能是 shell 已终止（awaiter 存活期间节点不会被回收），result_ 已是最终结果
        const auto iter = shell_->timers_.find(id_);
        if (iter == shell_->timers_.end())
            return true;

        if (iter->second.finished) {
            result_ = iter->second.result;
            return true;
        }
        return false;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::TimerAwaiter::await_suspend(coroutine_handle<> handle) {
        auto &node = shell_->timers_.find(id_)->second;
        node.handle = handle;
        node.out = &result_;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    TimerResult CoroutineActorShell<Type, Handler>::TimerAwaiter::await_resume() {
        return result_;
    }

#pragma endregion

#pragma region RequestAwaiter

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::RequestAwaiter::RequestAwaiter(CoroutineActorShell *shell, const int64_t sess)
        : shell_(shell),
          sess_(sess),
          result_{.package = nullptr, .ec = make_error_code(CoroutineErrc::kTerminated)} {
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::RequestAwaiter::~RequestAwaiter() {
        const auto iter = shell_->sessions_.find(sess_);
        if (iter == shell_->sessions_.end())
            return;

        auto &node = iter->second;
        node.consumed = true;
        node.handle = nullptr;
        node.out = nullptr;

        if (node.arrived) {
            shell_->sessions_.erase(iter);
            shell_->ident_.RecycleID(sess_);
        }
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    int64_t CoroutineActorShell<Type, Handler>::RequestAwaiter::GetSession() const {
        return sess_;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    bool CoroutineActorShell<Type, Handler>::RequestAwaiter::await_ready() {
        const auto iter = shell_->sessions_.find(sess_);
        if (iter == shell_->sessions_.end())
            return true;

        if (iter->second.finished) {
            result_ = std::move(iter->second.result);
            return true;
        }
        return false;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::RequestAwaiter::await_suspend(coroutine_handle<> handle) {
        auto &node = shell_->sessions_.find(sess_)->second;
        node.handle = handle;
        node.out = &result_;
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    RequestResult CoroutineActorShell<Type, Handler>::RequestAwaiter::await_resume() {
        return std::move(result_);
    }

#pragma endregion

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : Super(world, id),
          ident_(1),
          terminated_(false) {
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    CoroutineActorShell<Type, Handler>::~CoroutineActorShell() {
        // 兜底：未经 Dispose（如从未 Start）时销毁剩余根协程，此时容器仍然有效
        const auto roots = std::move(roots_);
        roots_.clear();

        for (auto *addr : roots) {
            coroutine_handle<>::from_address(addr).destroy();
        }
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::Spawn(ActorTask<> &&task) {
        if (terminated_)
            return;

        const auto handle = task.Release();
        if (!handle)
            return;

        handle.promise().root_done = &CoroutineActorShell::OnRootDone;
        handle.promise().root_ctx = this;
        handle.promise().shell = this;

        roots_.emplace(handle.address());
        handle.resume();
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    template<class Func>
    requires std::invocable<std::decay_t<Func> &>
          && std::same_as<std::invoke_result_t<std::decay_t<Func> &>, ActorTask<>>
    void CoroutineActorShell<Type, Handler>::Spawn(Func &&func) {
        if (terminated_)
            return;

        // 以值形参把可调用对象移入外层协程帧，保证其捕获在整个协程期间有效；外层 lambda 无捕获，可安全作为临时对象
        Spawn([](std::decay_t<Func> holder) -> ActorTask<> {
            co_await std::invoke(holder);
        }(std::forward<Func>(func)));
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    auto CoroutineActorShell<Type, Handler>::CreateTimer(const int64_t tick) -> TimerAwaiter {
        if (terminated_)
            return TimerAwaiter(this, -1);

        const auto tid = ident_.AcquireID();
        timers_.try_emplace(tid);

        this->ExpireAfter(tick, tid);
        return TimerAwaiter(this, tid);
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    auto CoroutineActorShell<Type, Handler>::CreateTimerAt(const int64_t tick) -> TimerAwaiter {
        if (terminated_)
            return TimerAwaiter(this, -1);

        const auto tid = ident_.AcquireID();
        timers_.try_emplace(tid);

        this->ExpireAt(tick, tid);
        return TimerAwaiter(this, tid);
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::CancelTimer(const int64_t tid) {
        const auto iter = timers_.find(tid);
        if (iter == timers_.end())
            return;

        // rpc 的超时 timer 不对外暴露，不允许取消
        auto &node = iter->second;
        if (node.finished || node.sess >= 0)
            return;

        // 节点保留到 kTimer Envelope 到达后再回收 id
        node.finished = true;
        node.result = TimerResult{.tick = -1, .ec = make_error_code(CoroutineErrc::kCancelled)};

        if (!node.handle)
            return;

        *node.out = node.result;
        node.out = nullptr;

        // 唤醒期间容器可能被修改，先取出句柄
        const auto waiter = std::exchange(node.handle, nullptr);
        waiter.resume();
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    auto CoroutineActorShell<Type, Handler>::Request(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg,
        const int64_t timeout
    ) -> RequestAwaiter {
        if (terminated_)
            return RequestAwaiter(this, -1);

        const auto sess = ident_.AcquireID();
        auto &node = sessions_[sess];

        if (timeout > 0) {
            const auto tid = ident_.AcquireID();

            auto &timer = timers_[tid];
            timer.sess = sess;
            timer.consumed = true;

            node.timer = tid;
            this->ExpireAfter(timeout, tid);
        }

        // 先登记 session 再发出请求
        this->SendRequest(flag, target, sess, std::move(pkg));
        return RequestAwaiter(this, sess);
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::HandleExecutable(Envelope &&evl) {
        // 唤醒的协程可能修改容器导致引用失效，所有容器操作都在 resume 之前完成
        switch (evl.type) {
            case EnvelopeType::kTimer: {
                const int64_t tid = evl.source;

                const auto iter = timers_.find(tid);
                if (iter == timers_.end())
                    return;

                auto &node = iter->second;
                node.arrived = true;

                coroutine_handle<> timer_waiter;
                coroutine_handle<> sess_waiter;

                // 已取消或所属 rpc 已结束的 timer 什么也不唤醒，只回收 id
                if (!node.finished) {
                    node.finished = true;
                    node.result = TimerResult{.tick = evl.extend, .ec = make_error_code(CoroutineErrc::kSuccess)};

                    if (node.handle) {
                        *node.out = node.result;
                        node.out = nullptr;
                        timer_waiter = std::exchange(node.handle, nullptr);
                    }

                    // rpc 超时：立即以 kTimeout 唤醒，session 保留到迟到的回包到达后再回收 sess id
                    if (node.sess >= 0) {
                        if (const auto sit = sessions_.find(node.sess); sit != sessions_.end() && !sit->second.finished) {
                            auto &sess = sit->second;
                            sess.finished = true;
                            sess.timer = -1;
                            sess.result = RequestResult{.package = nullptr, .ec = make_error_code(CoroutineErrc::kTimeout)};

                            if (sess.handle) {
                                *sess.out = std::move(sess.result);
                                sess.out = nullptr;
                                sess_waiter = std::exchange(sess.handle, nullptr);
                            }
                        }
                        node.sess = -1;
                    }
                }

                if (node.consumed) {
                    timers_.erase(iter);
                    ident_.RecycleID(tid);
                }

                if (timer_waiter)
                    timer_waiter.resume();

                if (sess_waiter)
                    sess_waiter.resume();
            }
            break;
            case EnvelopeType::kResponse: {
                const int64_t sess = evl.extend;

                const auto iter = sessions_.find(sess);
                if (iter == sessions_.end())
                    return;

                auto &node = iter->second;
                node.arrived = true;

                coroutine_handle<> waiter;

                // 已超时的 session 丢弃回包，只回收 sess id
                if (!node.finished) {
                    node.finished = true;
                    node.result = RequestResult{.package = std::move(evl.package), .ec = make_error_code(CoroutineErrc::kSuccess)};

                    // 超时 timer 失效，其 id 仍等自身的 kTimer Envelope 到达后回收
                    if (node.timer >= 0) {
                        if (const auto tit = timers_.find(node.timer); tit != timers_.end()) {
                            tit->second.finished = true;
                            tit->second.sess = -1;
                        }
                        node.timer = -1;
                    }

                    if (node.handle) {
                        *node.out = std::move(node.result);
                        node.out = nullptr;
                        waiter = std::exchange(node.handle, nullptr);
                    }
                }

                if (node.consumed) {
                    sessions_.erase(iter);
                    ident_.RecycleID(sess);
                }

                if (waiter)
                    waiter.resume();
            }
            break;
            default: {
                Super::HandleExecutable(std::move(evl));
            }
            break;
        }
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::Dispose() {
        terminated_ = true;

        // 未结束的等待全部以 kTerminated 结束，先收集句柄再统一唤醒
        std::vector<coroutine_handle<>> waiters;

        for (auto &[tid, node] : timers_) {
            if (node.finished)
                continue;

            node.finished = true;
            node.result = TimerResult{.tick = -1, .ec = make_error_code(CoroutineErrc::kTerminated)};

            if (node.handle) {
                *node.out = node.result;
                node.out = nullptr;
                waiters.emplace_back(std::exchange(node.handle, nullptr));
            }
        }

        for (auto &[sess, node] : sessions_) {
            if (node.finished)
                continue;

            node.finished = true;
            node.result = RequestResult{.package = nullptr, .ec = make_error_code(CoroutineErrc::kTerminated)};

            if (node.handle) {
                *node.out = std::move(node.result);
                node.out = nullptr;
                waiters.emplace_back(std::exchange(node.handle, nullptr));
            }
        }

        // 终止后不再处理 Envelope，节点无需等待回收；awaiter 析构时找不到节点即直接返回
        timers_.clear();
        sessions_.clear();

        // 唤醒后的新等待会因 terminated_ 立即以 kTerminated 返回
        for (const auto &waiter : waiters) {
            waiter.resume();
        }

        // 唤醒后仍未结束的根协程直接销毁
        const auto roots = std::move(roots_);
        roots_.clear();

        for (auto *addr : roots) {
            coroutine_handle<>::from_address(addr).destroy();
        }

        Super::Dispose();
    }

    template<ActorType Type, ActorShellHandlerType Handler>
    void CoroutineActorShell<Type, Handler>::OnRootDone(void *ctx, coroutine_handle<> handle, exception_ptr error) {
        auto *self = static_cast<CoroutineActorShell *>(ctx);

        if (error) {
            try {
                std::rethrow_exception(error);
            } catch (const std::exception &e) {
                if (auto *pipeline = self->GetPipeline()) {
                    pipeline->FireExceptionCaught(e);
                }
            } catch (...) {
            }
        }

        self->roots_.erase(handle.address());
        handle.destroy();
    }
}
