#pragma once

#include "actor/BaseActor.h"
#include "actor/player/PlayerID.h"

namespace uranus::actor {

    class ACTOR_API BasePlayer : public BaseActor {

    public:
        explicit BasePlayer(ActorContext *ctx);
        ~BasePlayer() override;

        virtual void OnReconnect() = 0;
    };
}
