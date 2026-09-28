#pragma once

#include "BaseActor.h"

namespace uranus::actor {

    class ACTOR_API BasePlayer : public BaseActor {

    public:
        explicit BasePlayer(ActorContext *ctx);
        ~BasePlayer() override;
    };
}
