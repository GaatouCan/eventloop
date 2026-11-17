#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    AsyncActorShell::AsyncActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    AsyncOperate *AsyncActorShell::findAsyncOperate(const int64_t id) const {
        const auto it = operateMap_.find(id);
        return it != operateMap_.end() ? it->second.get() : nullptr;
    }

    void AsyncActorShell::releaseAsyncOperate(int64_t id) {
        if (operateMap_.erase(id) > 0) {
            idAlloc_.recycleID(id);
        }
    }

    void AsyncActorShell::discardAsyncOperate(const int64_t id) {
        if (operateMap_.erase(id) > 0) {
            discardSet_.insert(id);
        }
    }

    void AsyncActorShell::recycleOperateID(const int64_t id) {
        if (discardSet_.erase(id) > 0) {
            idAlloc_.recycleID(id);
        }
    }

    void AsyncActorShell::spawnCoroutine(Awaitable<> &&coro) {
        auto &promise = coro.coro_.promise();
        promise.shell_ = this;
        promise.id_ = 1; // FIXME

        // TODO: register
    }

    void AsyncActorShell::onCoroutineCompleted(int64_t id) {
        // TODO
    }

    void AsyncActorShell::dispose() {
        for (auto &op: operateMap_ | std::views::values) {
            if (op != nullptr) {
                op->cancel(AsyncErrorCode::kShellShutdown);
            }
        }
        operateMap_.clear();
        AbstractActorShell::dispose();
    }

    void AsyncActorShell::handleExecutable(Envelope &&evl) noexcept {
        AbstractActorShell::handleExecutable(std::move(evl));
    }
}
