#include "actor/player/PlayerShell.h"
#include "actor/player/DefaultPlayerShellPipeline.h"

namespace uranus::actor {
    PlayerShell::PlayerShell(DefaultEventLoop<Envelope> *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() {
    }
}
