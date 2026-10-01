#pragma once

#include "actor/BaseActor.h"
#include "actor/service/ServiceID.h"

namespace uranus::actor {

    class ACTOR_API BaseService : public BaseActor {

    public:
        explicit BaseService(ActorContext *ctx);
        ~BaseService() override;
    };
}
