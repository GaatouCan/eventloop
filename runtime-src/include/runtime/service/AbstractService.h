#pragma once

#include "runtime.export.h"

#include <actor/BaseService.h>

namespace uranus::runtime {

    using actor::BaseService;
    using actor::ActorContext;

    class RUNTIME_API AbstractService : public BaseService {

    public:
        explicit AbstractService(ActorContext *ctx);
        ~AbstractService() override;
    };
}
