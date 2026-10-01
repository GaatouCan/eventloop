#include "actor/player/AbstractPlayer.h"
#include "actor/player/PlayerShell.h"

namespace uranus::actor {
    AbstractPlayer::AbstractPlayer(PlayerShell *shell)
        : BasePlayer(shell) {
    }

    AbstractPlayer::~AbstractPlayer() {
    }
}
