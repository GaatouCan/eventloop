#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/coro/Awaitbale.h"

#include <concepts>
#include <coroutine>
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

        friend class detail::AwaitableFrameBase;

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

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        int64_t EmplaceFrame(detail::AwaitableFrameBase *frame);
        bool RemoveFrame(int64_t key, detail::AwaitableFrameBase *frame);

        template<class Func>
        static Awaitable<void> InvokeCoroutine(Func task) {
            co_await std::invoke(task);
        }

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, unique_ptr<detail::AwaitableThread>> threads_;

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

        auto *base = iter->second;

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
        thread->PopFrame(base);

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