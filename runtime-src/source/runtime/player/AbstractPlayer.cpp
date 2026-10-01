#include "runtime/player/AbstractPlayer.h"
#include "runtime/player/PlayerShell.h"

namespace uranus::runtime {
    AbstractPlayer::AbstractPlayer(PlayerShell *shell)
        : BasePlayer(shell) {
    }

    AbstractPlayer::~AbstractPlayer() {
    }
}
