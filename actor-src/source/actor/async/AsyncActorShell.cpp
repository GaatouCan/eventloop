#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"

namespace uranus::actor::async {
    AsyncActorShell::AsyncContext::AsyncContext(AsyncActorShell *shell) noexcept
        : shell_(shell) {
    }

    AsyncActorShell::AsyncContext::~AsyncContext() {
    }

    AsyncActorShell *AsyncActorShell::AsyncContext::shell() const noexcept {
        return shell_;
    }

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(AsyncActorShell *shell) noexcept
        : shell_(shell),
          enqueue_(false) {
    }

    AsyncActorShell::ExecutorAdapter::~ExecutorAdapter() = default;

    AsyncActorShell::ExecutorAdapter::ExecutorAdapter(const ExecutorAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsyncActorShell::ExecutorAdapter &AsyncActorShell::ExecutorAdapter::operator=(const ExecutorAdapter &rhs) noexcept {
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
        return enqueue_ == rhs.enqueue_ && shell_ == rhs.shell_;
    }

    blocking_t AsyncActorShell::ExecutorAdapter::query(blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    execution_context &AsyncActorShell::ExecutorAdapter::query(context_t) const noexcept {
        return shell_->get_execution_context();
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

    AsyncActorShell *AsyncActorShell::ExecutorAdapter::shell() const noexcept {
        return shell_;
    }

    AsyncActorShell::AsyncDetached::AsyncDetached(AsyncActorShell *shell) noexcept
        : shell_(shell){

    }

    void AsyncActorShell::AsyncDetached::operator()(const std::exception_ptr &ex) const noexcept {
        shell_->pipeline()->fireException(ex);
    }

    AsyncActorShell::AsyncActorShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id),
          asyncCtx_(this) {
    }

    AsyncActorShell::~AsyncActorShell() {
    }

    execution_context &AsyncActorShell::get_execution_context() {
        return asyncCtx_;
    }

    AsyncActorShell::ExecutorAdapter AsyncActorShell::get_executor() noexcept {
        return ExecutorAdapter(this);
    }

    AsyncActorShell::AsyncDetached AsyncActorShell::detached() noexcept {
        return AsyncDetached{this};
    }

    AsyncOperate *AsyncActorShell::findAsyncOperate(int64_t id) const {
        const auto it = operates_.find(id);
        return it != operates_.end() ? it->second.get() : nullptr;
    }

    void AsyncActorShell::releaseAsyncOperate(const int64_t id) {
        const auto count = operates_.erase(id);

        assert(idAlloc_.isInUsing(id));
        assert(count > 0);

        idAlloc_.releaseID(id);
    }

    void AsyncActorShell::discardAsyncOperate(const int64_t id) {
        const auto count = operates_.erase(id);

        assert(idAlloc_.isInUsing(id));
        assert(count > 0);

        idAlloc_.discardID(id);
    }

    void AsyncActorShell::recycleOperateID(const int64_t id) {
        idAlloc_.recycleID(id);
    }

    void AsyncActorShell::dispose() {
        {
            decltype(operates_) temp;
            temp.swap(operates_);

            for (const auto &op : temp| std::views::values) {
                op->detach();
            }

            temp.clear();
        }
        AbstractActorShell::dispose();
    }

    void AsyncActorShell::handleExecutable(Envelope &&evl) noexcept {
        AbstractActorShell::handleExecutable(std::move(evl));
    }
}
