#include "actor/CoroutineActorShell.h"

#include <vector>

namespace uranus::actor {

    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1),
          key_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {
    }

    void CoroutineActorShell::Spawn(Awaitable<void> &&entry) {
        const int64_t id = id_alloc_.AcquireID();

        // 先注册再执行：协程运行期间可能再次 Spawn，unique_ptr 保证线程地址不随扩容变化
        auto *thread = threads_.try_emplace(id, make_unique<detail::AwaitableThread>(this, id, std::move(entry))).first->second.get();
        thread->Pump();

        if (thread->IsFinished()) {
            threads_.erase(id);
            id_alloc_.RecycleID(id);
        }
    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {
        // TODO: 何时以何种参数调用 Dispatch 由上层决定

        AbstractActorShell::HandleExecutable(std::move(evl));
    }

    void CoroutineActorShell::Dispose() {
        // 先清空登记再销毁全部协程帧，挂起中的协程不会再被唤醒
        frames_.clear();
        cancelled_keys_.clear();
        threads_.clear();

        AbstractActorShell::Dispose();
    }

    int64_t CoroutineActorShell::EmplaceFrame(detail::AwaitableFrameBase *frame) {
        const int64_t key = key_alloc_.AcquireID();
        [[maybe_unused]] const auto [it, res] = frames_.try_emplace(key, frame);
        if (res) {
            return key;
        }
        return -1;
    }

    bool CoroutineActorShell::RemoveFrame(const int64_t key, detail::AwaitableFrameBase *frame) {
        const auto it = frames_.find(key);
        if (it == frames_.end())
            return false;

        if (it->second != frame)
            return false;

        frames_.erase(it);
        if (!cancelled_keys_.contains(key))
            key_alloc_.RecycleID(key);
        frame->cancel_cb_ = nullptr;

        return true;
    }

    bool CoroutineActorShell::SetCancelCallback(const int64_t key, detail::CancellationFunctor &&cb) {
        const auto it = frames_.find(key);
        if (it == frames_.end() || cancelled_keys_.contains(key))
            return false;

        auto *frame = it->second;

        // 旧回调先移到局部，释放捕获时即使重入也不会访问已失效的 map 迭代器。
        auto previous = std::move(frame->cancel_cb_);
        frame->cancel_cb_ = std::move(cb);
        return true;
    }

    bool CoroutineActorShell::SetCompleteCallback(const int64_t key, detail::CompletionFunctor &&cb) {
        const auto it = frames_.find(key);
        if (it == frames_.end() || cancelled_keys_.contains(key))
            return false;

        auto *frame = it->second;

        // 旧回调先移到局部，释放捕获时即使重入也不会访问已失效的 map 迭代器。
        auto previous = std::move(frame->complete_cb_);
        frame->complete_cb_ = std::move(cb);
        return true;
    }

    bool CoroutineActorShell::CancelOperation(const int64_t key) {
        AnyInvocable<void()> cb;

        {
            const auto it = frames_.find(key);
            if (it == frames_.end() || !it->second->cancel_cb_)
                return false;

            auto *frame = it->second;
            // 必须先标记再调用回调，回调可能同步 Complete 并进入 Dispatch。
            if (!cancelled_keys_.insert(key).second)
                return false;

            cb = std::move(frame->cancel_cb_);
            frame->cancel_cb_ = nullptr;
        }

        // 回调可以同步 Complete 并销毁叶子帧，此后不得再访问原等待记录。
        // 若回调抛异常，保持等待，由后续正常完成处理；本次回调已被消费。
        try {
            std::invoke(cb);
        } catch (const std::exception &e) {
            SPDLOG_ERROR("CoroutineActorShell cancellation callback[{}] failed: {}", key, e.what());
        } catch (...) {
            SPDLOG_ERROR("CoroutineActorShell cancellation callback[{}] failed", key);
        }
        return true;
    }
}
