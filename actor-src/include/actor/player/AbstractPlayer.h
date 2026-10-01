#pragma once

#include "actor/BasePlayer.h"


namespace uranus::actor {

    class PlayerShell;

    class ACTOR_API AbstractPlayer : public BasePlayer {

    public:
        explicit AbstractPlayer(PlayerShell *shell);
        ~AbstractPlayer() override;
    };
}
