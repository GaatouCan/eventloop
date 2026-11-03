#include "actor/coro/AsioExecutorAdapter.h"
#include "actor/coro/CoroutineActorShell.h"

namespace uranus::actor::coro {
    AsioExecutorAdapter::AsioExecutorAdapter()
        : enqueue_(false) {
    }

    AsioExecutorAdapter::~AsioExecutorAdapter() {
    }

    AsioExecutorAdapter::AsioExecutorAdapter(CoroutineActorShell *shell)
        : enqueue_(false) {
        if (shell != nullptr) {
            shell_ = std::dynamic_pointer_cast<CoroutineActorShell>(shell->shared_from_this());
        }
    }

    bool AsioExecutorAdapter::operator==(const AsioExecutorAdapter &rhs) const noexcept {
        return enqueue_ == rhs.enqueue_
            && !shell_.owner_before(rhs.shell_)
            && !rhs.shell_.owner_before(shell_);
    }

    AsioExecutorAdapter::AsioExecutorAdapter(const AsioExecutorAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsioExecutorAdapter &AsioExecutorAdapter::operator=(const AsioExecutorAdapter &rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    AsioExecutorAdapter::AsioExecutorAdapter(AsioExecutorAdapter &&rhs) noexcept
        : shell_(std::move(rhs.shell_)),
          enqueue_(rhs.enqueue_) {
    }

    AsioExecutorAdapter &AsioExecutorAdapter::operator=(AsioExecutorAdapter &&rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    asio::execution::blocking_t AsioExecutorAdapter::query(asio::execution::blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    AsioExecutorAdapter AsioExecutorAdapter::require(asio::execution::blocking_t::never_t) const noexcept {
        auto result = *this;
        result.enqueue_ = true;
        return result;
    }

    AsioExecutorAdapter AsioExecutorAdapter::require(asio::execution::blocking_t::possibly_t) const noexcept {
        auto result = *this;
        result.enqueue_ = false;
        return result;
    }

    shared_ptr<CoroutineActorShell> AsioExecutorAdapter::GetActorShell() const {
        return shell_.expired() ? nullptr : shell_.lock();
    }
}
