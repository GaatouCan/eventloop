#include "actor/coro/ActorShellAdapter.h"

namespace uranus::actor::coro {
    ActorShellAdapter::ActorShellAdapter()
        : shell_(nullptr) {
    }

    ActorShellAdapter::~ActorShellAdapter() {
    }

    ActorShellAdapter::ActorShellAdapter(const ActorShellAdapter &rhs) noexcept {
    }

    ActorShellAdapter &ActorShellAdapter::operator=(const ActorShellAdapter &rhs) noexcept {
    }

    ActorShellAdapter::ActorShellAdapter(ActorShellAdapter &&rhs) noexcept {
    }

    ActorShellAdapter &ActorShellAdapter::operator=(ActorShellAdapter &&rhs) noexcept {
    }
}
