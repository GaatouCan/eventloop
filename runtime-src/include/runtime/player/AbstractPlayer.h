#pragma once

#include "runtime.export.h"

#include <actor/BasePlayer.h>

namespace uranus::runtime {

    using actor::BasePlayer;

    class PlayerShell;

    class RUNTIME_API AbstractPlayer : public BasePlayer {

    public:
        explicit AbstractPlayer(PlayerShell *shell);
        ~AbstractPlayer() override;
    };
}
