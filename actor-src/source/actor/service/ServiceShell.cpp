#include "actor/service/ServiceShell.h"

namespace uranus::actor {
    ServiceShell::ServiceShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : AbstractActorShell(loop, id) {
    }

    ServiceShell::~ServiceShell() {
    }
}
