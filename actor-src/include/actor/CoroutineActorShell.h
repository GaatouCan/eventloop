#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/Awaitbale.h"

#include <concepts>
#include <coroutine>
#include <cstdint>
#include <functional>
#include <typeinfo>
#include <type_traits>
#include <utility>
#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <common/IdentAllocator.h>
#include <spdlog/spdlog.h>


namespace uranus::actor {

    using absl::flat_hash_map;
    using absl::flat_hash_set;


    class ACTOR_API CoroutineActorShell : public AbstractActorShell {

        friend class detail::BaseAwaitableFrame;

    public:
        CoroutineActorShell(GameWorld *world, const ExecutorID &id);
        ~CoroutineActorShell() override;

        void Spawn(Awaitable<void> &&entry);

        template<class Func>
        requires std::invocable<Func &> && std::same_as<std::invoke_result_t<Func &>, Awaitable<void>>
        void Spawn(Func task) {
            this->Spawn(InvokeCoroutine(std::move(task)));
        }

        template<class... Args>
        requires (sizeof...(Args) <= 1)
        void Dispatch(int64_t key, Args &&... args);

        // 只能在所属 Actor 上下文调用；操作已结束时返回 false。
        bool SetCancelCallback(int64_t key, detail::CancellationFunctor &&cb);
        bool SetCompleteCallback(int64_t key, detail::CompletionFunctor &&cb);

        // 先注册再取消，不保存取消请求；返回 true 仅表示调用了回调，不表示取消成功。
        // 调用前移除回调，支持回调同步 Complete 和重入 CancelOperation。
        bool CancelOperation(int64_t key);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        struct PendingFrameNode {
            detail::BaseAwaitableFrame *frame = nullptr;
            detail::CancellationFunctor cancel_cb;
            detail::CompletionFunctor complete_cb;
        };

        int64_t EmplaceFrame(detail::BaseAwaitableFrame *frame);
        bool RemoveFrame(int64_t key, detail::BaseAwaitableFrame *frame);

        template<class Func>
        static Awaitable<void> InvokeCoroutine(Func task) {
            co_await std::invoke(task);
        }

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, unique_ptr<detail::AwaitableThread>> threads_;

        IdentAllocator<int64_t, false> key_alloc_;
        /** 挂起操作及其回调，每条线程同一时刻最多一项。 */
        flat_hash_map<int64_t, PendingFrameNode> frames_;
        /** 已请求取消的 key：帧完成后仍保留，等迟到的 Dispatch 到达才回收。 */
        flat_hash_set<int64_t> cancelled_keys_;
    };

    template<class... Args>
    requires (sizeof...(Args) <= 1)
    void CoroutineActorShell::Dispatch(const int64_t key, Args &&... args) {
        const auto iter = frames_.find(key);
        if (iter == frames_.end()) {
            if (cancelled_keys_.erase(key) != 0) {
                key_alloc_.RecycleID(key);
                return;
            }

            SPDLOG_WARN("CoroutineActorShell[{}-{}] dispatch to non-suspended key[{}]",
                this->GetExecutorID().loop,
                this->GetExecutorID().index,
                key
            );
            return;
        }

        PendingFrameNode node;

        // 先注销再写入结果；取消操作的 key 留到下一次无帧 Dispatch 时回收。
        if constexpr (sizeof...(Args) == 0) {
            if (dynamic_cast<detail::AwaitableFrame<void> *>(iter->second.frame) == nullptr) {
                SPDLOG_ERROR("CoroutineActorShell[{}-{}] dispatch to key[{}] with mismatched type[void]",
                    this->GetExecutorID().loop,
                    this->GetExecutorID().index,
                    key
                );
                return;
            }

            node = std::move(iter->second);
            frames_.erase(iter);
        } else {
            // 参数个数为 1 时才会展开，不会出现 AwaitableFrame<>
            auto *frame = dynamic_cast<detail::AwaitableFrame<std::remove_cvref_t<Args>...> *>(iter->second.frame);
            if (frame == nullptr) {
                SPDLOG_ERROR("CoroutineActorShell[{}-{}] dispatch to key[{}] with mismatched type[{}]",
                    this->GetExecutorID().loop,
                    this->GetExecutorID().index,
                    key,
                    typeid(Args).name()...
                );
                return;
            }

            node = std::move(iter->second);
            frames_.erase(iter);
            try {
                frame->return_value(std::forward<Args>(args)...);
            } catch (...) {
                // 已取得最终完成权；结果构造失败也必须结束等待。
                frame->exception_ = std::current_exception();
            }
        }

        if (!cancelled_keys_.contains(key))
            key_alloc_.RecycleID(key);

        // 先注销再释放回调，随后才恢复业务协程；正常完成不触发取消回调。
        node.cancel_cb = nullptr;

        // 叶子帧出栈，等价于 final_suspend；叶子帧本身由调用方帧中的临时 Awaitable 销毁
        auto *thread = node.frame->thread_;
        thread->PopFrame(node.frame);

        {
            auto functor = std::move(node.complete_cb);
            node.complete_cb = nullptr;

            if (functor) {
                std::invoke(functor);
            }
        }

        // 在发起函数内同步完成：外层 Pump 看到栈顶变化后会继续恢复调用方，并由其调用者负责注销
        if (thread->IsPumping())
            return;

        thread->Pump();

        if (thread->IsFinished()) {
            const int64_t id = thread->GetThreadID();
            threads_.erase(id);
            id_alloc_.RecycleID(id);
        }
    }
}

#include "actor/coro/internal/Awaitable.inl"

namespace uranus::actor {
    template<class T = CoroutineActorShell>
    requires std::derived_from<T, CoroutineActorShell>
    [[nodiscard]] constexpr detail::CurrentCoroutineActorShell<T> GetCurrentShell() noexcept {
        return {};
    }
}
