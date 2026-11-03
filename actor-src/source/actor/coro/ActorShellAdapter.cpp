#include "actor/coro/ActorShellAdapter.h"
#include "actor/coro/CoroutineActorShell.h"

namespace uranus::actor::coro {
    ActorShellAdapter::ActorShellAdapter()
        : enqueue_(false) {
    }

    ActorShellAdapter::~ActorShellAdapter() {
    }

    ActorShellAdapter::ActorShellAdapter(CoroutineActorShell *shell)
        : enqueue_(false) {
        if (shell != nullptr) {
            shell_ = std::dynamic_pointer_cast<CoroutineActorShell>(shell->shared_from_this());
        }
    }

    bool ActorShellAdapter::operator==(const ActorShellAdapter &rhs) const noexcept {
        return enqueue_ == rhs.enqueue_
            && !shell_.owner_before(rhs.shell_)
            && !rhs.shell_.owner_before(shell_);
    }

    ActorShellAdapter::ActorShellAdapter(const ActorShellAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    ActorShellAdapter &ActorShellAdapter::operator=(const ActorShellAdapter &rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    ActorShellAdapter::ActorShellAdapter(ActorShellAdapter &&rhs) noexcept
        : shell_(std::move(rhs.shell_)),
          enqueue_(rhs.enqueue_) {
    }

    ActorShellAdapter &ActorShellAdapter::operator=(ActorShellAdapter &&rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    asio::execution::blocking_t ActorShellAdapter::query(asio::execution::blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    ActorShellAdapter ActorShellAdapter::require(asio::execution::blocking_t::never_t) const noexcept {
        auto result = *this;
        result.enqueue_ = true;
        return result;
    }

    ActorShellAdapter ActorShellAdapter::require(asio::execution::blocking_t::possibly_t) const noexcept {
        auto result = *this;
        result.enqueue_ = false;
        return result;
    }
}
