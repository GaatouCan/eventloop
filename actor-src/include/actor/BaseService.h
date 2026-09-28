#pragma once

#include "BaseActor.h"

namespace uranus::actor {

    class ACTOR_API BaseService : public BaseActor {

    public:
        explicit BaseService(ActorContext *ctx);
        ~BaseService() override;
    };
}
