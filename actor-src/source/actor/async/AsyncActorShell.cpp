#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    namespace detail {
        AsyncOperate::AsyncOperate() {
        }

        AsyncOperate::~AsyncOperate() {
        }
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter()
        : enqueue_(false) {
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(const shared_ptr<AsyncActorShell> &shell)
        : shell_(shell),
          enqueue_(false) {
    }

    AsyncActorShell::ExecutorAdapter::~ExecutorAdapter() = default;

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(const ExecutorAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(
        const ExecutorAdapter &rhs) noexcept {
        if (this != &rhs) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(ExecutorAdapter &&rhs) noexcept
        : enqueue_(rhs.enqueue_) {
        std::swap(shell_, rhs.shell_);
        rhs.enqueue_ = false;
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(ExecutorAdapter &&rhs) noexcept {
        if (this != &rhs) {
            std::swap(shell_, rhs.shell_);
            enqueue_ = rhs.enqueue_;

            rhs.enqueue_ = false;
        }
        return *this;
    }

    bool AsyncActorShell::ExecutorAdapter::operator==(const ExecutorAdapter &rhs) const noexcept {
        return enqueue_ == rhs.enqueue_
               && !shell_.owner_before(rhs.shell_)
               && !rhs.shell_.owner_before(shell_);
    }

    blocking_t AsyncActorShell::ExecutorAdapter::query(blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    execution_context &AsyncActorShell::ExecutorAdapter::query(context_t) const noexcept {
        return *shell_.lock();
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::ExecutorAdapter::require(blocking_t::never_t) const noexcept {
        auto res = *this;
        res.enqueue_ = true;
        return res;
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::ExecutorAdapter::require(blocking_t::possibly_t) const noexcept {
        auto res = *this;
        res.enqueue_ = false;
        return res;
    }

    AsyncActorShell *AsyncActorShell::ExecutorAdapter::GetActorShell() const {
        if (shell_.expired())
            return nullptr;
        return shell_.lock().get();
    }

    AsyncActorShell::AsyncActorShell(GameWorld *world)
        : AbstractActorShell(world),
          id_alloc_(1) {
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::get_executor() {
        return ExecutorAdapter{std::dynamic_pointer_cast<AsyncActorShell>(shared_from_this())};
    }

    // int64_t AsyncActorShell::RegisterAsyncObject(AsyncObject *obj, const uint32_t count) {
    //     if (obj == nullptr)
    //         return -1;
    //
    //     assert(count > 0);
    //
    //     const auto id = id_alloc_.AcquireID();
    //     const auto [it, res] = obj_map_.try_emplace(id, PendingNode{.obj = obj, .count = count});
    //
    //     if (res)
    //         return id;
    //
    //     return -1;
    // }
    //
    // AsyncObject *AsyncActorShell::TakeAsyncObject(const int64_t id, uint32_t sub) {
    //     const auto it = obj_map_.find(id);
    //     if (it == obj_map_.end()) {
    //         return nullptr;
    //     }
    //
    //     auto &[ptr, count] = it->second;
    //
    //     auto *res = ptr;
    //     ptr = nullptr;
    //
    //     count = sub > count ? 0 : count - sub;
    //     if (count == 0) {
    //         id_alloc_.RecycleID(id);
    //         obj_map_.erase(it);
    //     }
    //
    //     return res;
    // }

    detail::AsyncOperate *AsyncActorShell::FindOpearte(const int64_t id) {
        const auto it = oper_map_.find(id);
        return it != oper_map_.end() ? it->second.get() : nullptr;
    }

    void AsyncActorShell::ReleaseOpearte(const int64_t id) {
        if (oper_map_.erase(id) > 0) {
            id_alloc_.RecycleID(id);
        }
    }

    void AsyncActorShell::HandleExecutable(Envelope &&evl) {
        AbstractActorShell::HandleExecutable(std::move(evl));
    }

    void AsyncActorShell::Dispose() {
        for (const auto &obj: oper_map_ | std::views::values) {
            if (obj != nullptr) {
                obj->Cancel(AsyncErrorCode::kShellShutdown);
            }
        }
        oper_map_.clear();
        AbstractActorShell::Dispose();
    }

    std::string AsyncActorShellErrorCategory::message(int val) const {
        switch (static_cast<AsyncErrorCode>(val)) {
            case AsyncErrorCode::kIdentAllocateFailed:
                return "Shell failed to allocate identify";
            case AsyncErrorCode::kOperationCanceled:
                return "Operation canceled";
            case AsyncErrorCode::kShellShutdown:
                return "Actor shell has shutdown";
            case AsyncErrorCode::kTimeout:
                return "Timeout";
        }
        return "";
    }
}
