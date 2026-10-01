#include "actor/service/AbstractService.h"
#include "actor/service/ServiceShell.h"

namespace uranus::actor {
    AbstractService::AbstractService(ServiceShell *shell)
        : BaseService(shell) {
    }

    AbstractService::~AbstractService() {
    }
}
