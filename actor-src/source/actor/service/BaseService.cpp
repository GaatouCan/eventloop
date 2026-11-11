#include "actor/service/BaseService.h"

namespace uranus::actor::service {

    const common::AttributeKey<ServiceID> kServiceIDKey;

    BaseService::BaseService(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BaseService::~BaseService() = default;
}
