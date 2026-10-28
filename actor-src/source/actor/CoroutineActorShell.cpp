#include "actor/CoroutineActorShell.h"

#include <vector>

namespace uranus::actor {
    CoroutineAwaiter::CoroutineAwaiter() = default;
    CoroutineAwaiter::~CoroutineAwaiter() = default;

    CoroutineActorShell::CoroutineActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    CoroutineActorShell::~CoroutineActorShell() {
    }

    int64_t CoroutineActorShell::RegisterCoroutine(
        const void *owner,
        const std::coroutine_handle<> handle,
        CoroutineAwaiter *awaiter
    ) {
        const auto id = id_alloc_.AcquireID();
        pending_.insert_or_assign(id, PendingCoroutine{
            .owner = owner,
            .handle = handle,
            .awaiter = awaiter,
        });
        return id;
    }

    bool CoroutineActorShell::ResumeCoroutine(const int64_t id, Envelope &&evl) {
        if (const auto iter = pending_.find(id); iter != pending_.end()) {
            // 先移出登记并回收 id，恢复后的协程可能立即再次挂起并申请新 id
            const auto node = iter->second;
            pending_.erase(iter);
            id_alloc_.RecycleID(id);

            node.awaiter->OnComplete(std::move(evl));
            node.handle.resume();
            return true;
        }

        // 已取消协程的迟到 Envelope：此时才可以安全回收 id
        if (const auto iter = cancelled_.find(id); iter != cancelled_.end()) {
            cancelled_.erase(iter);
            id_alloc_.RecycleID(id);
            return true;
        }

        return false;
    }

    size_t CoroutineActorShell::CancelCoroutine(const void *owner, const std::error_code ec) {
        // 恢复的协程可能重入修改 pending_，先收集 id 再逐个处理
        std::vector<int64_t> targets;
        for (const auto &[id, node] : pending_) {
            if (owner == nullptr || node.owner == owner) {
                targets.push_back(id);
            }
        }

        size_t count = 0;
        for (const auto id : targets) {
            const auto iter = pending_.find(id);
            if (iter == pending_.end())
                continue;

            const auto node = iter->second;
            pending_.erase(iter);
            cancelled_.insert(id);

            node.awaiter->OnCancel(ec);
            node.handle.resume();
            ++count;
        }

        return count;
    }

    void CoroutineActorShell::ReleaseCoroutine(const int64_t id) {
        if (const auto iter = pending_.find(id); iter != pending_.end()) {
            pending_.erase(iter);
            cancelled_.insert(id);
        }
    }

    void CoroutineActorShell::HandleExecutable(Envelope &&evl) {
        int64_t id = -1;
        switch (evl.type) {
            case EnvelopeType::kTimer: id = evl.source; break;
            case EnvelopeType::kResponse: id = evl.extend; break;
            default: break;
        }

        if (id >= 0 && ResumeCoroutine(id, std::move(evl)))
            return;

        AbstractActorShell::HandleExecutable(std::move(evl));
    }

    void CoroutineActorShell::Dispose() {
        // 关停前以取消唤醒所有挂起的协程，让它们有机会走完清理逻辑
        CancelCoroutine(nullptr, std::make_error_code(std::errc::operation_canceled));
        AbstractActorShell::Dispose();
    }
}
