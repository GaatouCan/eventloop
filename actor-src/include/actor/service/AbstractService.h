#pragma once

#include "actor/BaseService.h"

namespace uranus::actor {

    class ServiceShell;

    class ACTOR_API AbstractService : public BaseService {

    public:
        explicit AbstractService(ServiceShell *shell);
        ~AbstractService() override;
    };
}
