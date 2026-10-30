#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/Awaitbale.h"
#include "actor/coro/AwaitableThread.h"

#include <concepts>
#include <coroutine>
#include <functional>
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

        friend class detail::AwaitableFrameBase;

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        /**
         * 注册一条以 entry 为入口的协程线程并立即开始执行，同步执行完毕的线程会被立即注销。
         * 只能在本 shell 的执行上下文内调用（包括在协程内部再次 Spawn）。
         */
        void Spawn(Awaitable<void> &&entry);

        /** 闭包按值保存到入口协程帧中，确保捕获对象在子协程挂起期间仍然存活。 */
        template<class F>
        requires std::invocable<F &> && std::same_as<std::invoke_result_t<F &>, Awaitable<void>>
        void Spawn(F entry) {
            this->Spawn(RunEntry(std::move(entry)));
        }

        /**
         * 唤醒以 key 挂起在 AsyncInitiate 上的帧：写入结果并将其弹出，由调用方帧在 await_resume 中取出。
         * 可在发起函数内同步调用（同步完成），此时只弹出帧，由正在执行的 Pump 继续推进。
         * 不带参数时唤醒 AwaitableFrame<void>；带一个参数时帧类型必须为 AwaitableFrame<std::remove_cvref_t<T>>。
         * 类型不一致时保留登记，只记录日志。
         */
        template<class... Args>
        requires (sizeof...(Args) <= 1)
        void Dispatch(int64_t key, Args &&... args);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        template<class F>
        static Awaitable<void> RunEntry(F entry) {
            // 不能直接 Spawn(entry())，临时协程 lambda 的闭包可能先于协程结束而销毁。
            co_await std::invoke(entry);
        }

        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, unique_ptr<AwaitableThread>> threads_;

        /** 分配交给发起函数的 key，与线程 id 分开 */
        IdentAllocator<int64_t, false> key_alloc_;
        /** 挂起在 AsyncInitiate 上的帧，每条线程同一时刻最多一项 */
        flat_hash_map<int64_t, detail::AwaitableFrameBase *> frames_;
    };

    template<class... Args>
    requires (sizeof...(Args) <= 1)
    void CoroutineActorShell::Dispatch(const int64_t key, Args &&... args) {
        const auto iter = frames_.find(key);
        if (iter == frames_.end()) {
            SPDLOG_WARN("CoroutineActorShell[{}-{}] dispatch to non-suspended key[{}]",
                this->GetExecutorID().loop,
                this->GetExecutorID().index,
                key
            );
            return;
        }

        detail::AwaitableFrameBase *base = iter->second;

        // 先注销再写入结果，重复或迟到的 Dispatch 将查不到该帧
        if constexpr (sizeof...(Args) == 0) {
            if (dynamic_cast<detail::AwaitableFrame<void> *>(base) == nullptr) {
                SPDLOG_ERROR("CoroutineActorShell[{}-{}] dispatch to key[{}] with mismatched type[void]",
                    this->GetExecutorID().loop,
                    this->GetExecutorID().index,
                    key
                );
                return;
            }

            frames_.erase(iter);
            key_alloc_.RecycleID(key);
        } else {
            // 参数个数为 1 时才会展开，不会出现 AwaitableFrame<>
            auto *frame = dynamic_cast<detail::AwaitableFrame<std::remove_cvref_t<Args>...> *>(base);
            if (frame == nullptr) {
                SPDLOG_ERROR("CoroutineActorShell[{}-{}] dispatch to key[{}] with mismatched type[{}]",
                    this->GetExecutorID().loop,
                    this->GetExecutorID().index,
                    key,
                    typeid(Args).name()...
                );
                return;
            }

            frames_.erase(iter);
            key_alloc_.RecycleID(key);
            frame->return_value(std::forward<Args>(args)...);
        }

        // 叶子帧出栈，等价于 final_suspend；叶子帧本身由调用方帧中的临时 Awaitable 销毁
        auto *thread = base->thread_;
        thread->top_ = base->caller_;

        // 在发起函数内同步完成：外层 Pump 看到栈顶变化后会继续恢复调用方，并由其调用者负责注销
        if (thread->pumping_)
            return;

        thread->Pump();

        if (thread->IsFinished()) {
            const int64_t id = thread->GetThreadID();
            threads_.erase(id);
            id_alloc_.RecycleID(id);
        }
    }
}
