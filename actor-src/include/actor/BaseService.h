#pragma once

#include "actor/BaseActor.h"
#include "actor/service/ServiceID.h"

#include <common/AttributeKey.h>

namespace uranus::actor {

    inline const auto kServiceIDKey = AttributeKey<ServiceID>();

    class ACTOR_API BaseService : public BaseActor {

    public:
        explicit BaseService(ActorContext *ctx);
        ~BaseService() override;
    };
}
