#include "actor/coro/ActorShellAdapter.h"
#include "actor/coro/CoroutineActorShell.h"


namespace uranus::actor::coro {
    ActorShellAdapter::ActorShellAdapter() {
    }

    ActorShellAdapter::~ActorShellAdapter() {
    }

    ActorShellAdapter::ActorShellAdapter(CoroutineActorShell *shell) {
        if (shell != nullptr) {
            shell_ = std::dynamic_pointer_cast<CoroutineActorShell>(shell->shared_from_this());
        }
    }

    bool ActorShellAdapter::operator==(const ActorShellAdapter &rhs) const noexcept {
        return !shell_.owner_before(rhs.shell_)
            && !rhs.shell_.owner_before(shell_);
    }

    ActorShellAdapter::ActorShellAdapter(const ActorShellAdapter &rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
        }
    }

    ActorShellAdapter &ActorShellAdapter::operator=(const ActorShellAdapter &rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
        }
        return *this;
    }

    ActorShellAdapter::ActorShellAdapter(ActorShellAdapter &&rhs) noexcept {
        shell_ = rhs.shell_;
    }

    ActorShellAdapter &ActorShellAdapter::operator=(ActorShellAdapter &&rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
        }
        return *this;
    }
}
