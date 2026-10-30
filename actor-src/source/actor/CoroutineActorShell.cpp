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
        key_alloc_.RecycleID(key);

        return true;
    }
}
