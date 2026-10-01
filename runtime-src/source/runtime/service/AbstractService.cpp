#include "runtime/service/AbstractService.h"

namespace uranus::runtime {
    AbstractService::AbstractService(ActorContext *ctx)
        : BaseService(ctx) {
    }

    AbstractService::~AbstractService() {
    }
}
