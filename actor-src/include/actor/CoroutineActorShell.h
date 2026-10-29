#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/Awaitbale.h"
#include "actor/coro/AwaitableThread.h"

#include <concepts>
#include <coroutine>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>
#include <spdlog/spdlog.h>


namespace uranus::actor {

    using absl::flat_hash_map;
    using absl::flat_hash_set;


    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

        friend struct detail::SuspendAwaiter;

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        /**
         * 注册一条以 entry 为入口的协程线程并立即开始执行，同步执行完毕的线程会被立即注销。
         * 只能在本 shell 的执行上下文内调用（包括在协程内部再次 Spawn）。
         */
        void Spawn(Awaitable<void> &&entry);

        /**
         * 唤醒以 key 挂起在 SuspendKey 上的帧：写入结果并将其弹出，由调用方帧在 await_resume 中取出 value。
         * 帧类型必须与 value 类型完全一致（AwaitableFrame<std::remove_cvref_t<T>>），不一致时保留登记，只记录日志。
         */
        template<class T>
        void Dispatch(int64_t key, T &&value);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, unique_ptr<AwaitableThread>> threads_;

        /** 挂起在 SuspendKey 上的帧，每条线程同一时刻最多一项 */
        flat_hash_map<int64_t, detail::AwaitableFrameBase *> frames_;
    };

    template<class T>
    void CoroutineActorShell::Dispatch(const int64_t key, T &&value) {
        using FrameType = detail::AwaitableFrame<std::remove_cvref_t<T>>;

        const auto iter = frames_.find(key);
        if (iter == frames_.end()) {
            SPDLOG_WARN("CoroutineActorShell[{}-{}] dispatch to non-suspended key[{}]",
                this->GetExecutorID().loop,
                this->GetExecutorID().index,
                key
            );
            return;
        }

        auto *frame = dynamic_cast<FrameType *>(iter->second);
        if (frame == nullptr) {
            SPDLOG_ERROR("CoroutineActorShell[{}-{}] dispatch to key[{}] with mismatched type[{}]",
                this->GetExecutorID().loop,
                this->GetExecutorID().index,
                key,
                typeid(T).name()
            );
            return;
        }

        // 先注销再唤醒，重复或迟到的 Dispatch 将查不到该帧
        frames_.erase(iter);
        frame->return_value(std::forward<T>(value));

        // 叶子帧出栈，等价于 final_suspend；叶子帧本身由调用方帧中的临时 Awaitable 销毁
        auto *thread = frame->thread_;
        thread->top_ = frame->caller_;
        thread->Pump();

        if (thread->IsFinished()) {
            const int64_t id = thread->GetThreadID();
            threads_.erase(id);
            id_alloc_.RecycleID(id);
        }
    }
}
