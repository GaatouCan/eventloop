#include "actor/ActorShell.h"

namespace uranus::actor {
    ActorShell::ActorShell() = default;
    ActorShell::~ActorShell() = default;

    void ActorShell::PushEnvelope(Envelope &&evl) {
        this->Execute(std::move(evl));
    }
}
