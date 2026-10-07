#include "actor/BaseService.h"

namespace uranus::actor {

    const AttributeKey<ServiceID> kServiceIDKey;

    BaseService::BaseService(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BaseService::~BaseService() = default;
}
