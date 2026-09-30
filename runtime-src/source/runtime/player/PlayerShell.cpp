#include "runtime/player/PlayerShell.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/player/DefaultPlayerShellPipeline.h"

namespace uranus::runtime {
    PlayerShell::PlayerShell(GameWorldEngine *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultPlayerShellPipeline>(this);
    }

    PlayerShell::~PlayerShell() {
    }
}
