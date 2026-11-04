#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async {
    AsyncActorShell::ExecutorAdapter::ExecutorAdapter()
        : shell_(nullptr),
          enqueue_(false) {
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(AsyncActorShell *shell)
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
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
        rhs.shell_ = nullptr;
        rhs.enqueue_ = false;
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(ExecutorAdapter &&rhs) noexcept {
        if (this != &rhs) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;

            rhs.shell_ = nullptr;
            rhs.enqueue_ = false;
        }
        return *this;
    }

    bool AsyncActorShell::ExecutorAdapter::operator==(const ExecutorAdapter &rhs) const noexcept {
        return shell_ == rhs.shell_ && enqueue_ == rhs.enqueue_;
    }

    blocking_t AsyncActorShell::ExecutorAdapter::query(blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    execution_context &AsyncActorShell::ExecutorAdapter::query(context_t) const noexcept {
        return *shell_;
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
        return shell_;
    }

    AsyncActorShell::AsyncActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          id_alloc_(1) {
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::get_executor() {
        return ExecutorAdapter{this};
    }

    int64_t AsyncActorShell::RegisterAsyncObject(AsyncObject *obj) {
        if (obj == nullptr)
            return -1;

        const auto id = id_alloc_.AcquireID();
        const auto [it, res] = obj_map_.try_emplace(id, obj);

        if (res)
            return id;

        return -1;
    }

    AsyncObject *AsyncActorShell::TakeAsyncObject(const int64_t id, const bool recycle) {
        const auto it = obj_map_.find(id);
        if (it == obj_map_.end()) {
            id_alloc_.RecycleID(id);
            return nullptr;
        }

        auto *res = it->second;
        obj_map_.erase(it);

        if (recycle) {
            id_alloc_.RecycleID(id);
        }

        return res;
    }

    bool AsyncActorShell::RecycleObjectID(const int64_t id) {
        if (obj_map_.contains(id))
            return false;

        id_alloc_.RecycleID(id);
        return true;
    }

    void AsyncActorShell::HandleExecutable(Envelope &&evl) {
        AbstractActorShell::HandleExecutable(std::move(evl));
    }

    void AsyncActorShell::Dispose() {
        // TODO:
        AbstractActorShell::Dispose();
    }
}
