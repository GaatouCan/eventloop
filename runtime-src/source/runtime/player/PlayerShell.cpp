#include "runtime/player/PlayerShell.h"
#include "runtime/GameWorldEngine.h"

namespace uranus::runtime {
    PlayerShell::PlayerShell(GameWorldEngine *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
    }

    PlayerShell::~PlayerShell() {
    }
}
