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
        coro.coro_.promise().shell_ = this;
        // TODO: register
        // TODO: 首次恢复前接管帧所有权并登记为根任务；完成通知由根任务的
        // final_suspend 安排，不能只在这里 resume() 后检查 done()。
    }

    void AsyncActorShell::completeCoroutine(int64_t id) {
        // TODO: 在所属 Shell 的后续完成事件中调用；事件由根任务的 final_suspend 安排。
        // 确认任务仍被登记且已最终挂起，读取并处理结果/异常，再移除句柄并销毁根帧。
        // 只处理根任务；子帧由父协程中的 awaiter 负责回收。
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
