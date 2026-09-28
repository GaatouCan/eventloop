#include "actor/BaseService.h"

namespace uranus::actor {
    BaseService::BaseService(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BaseService::~BaseService() = default;
}
