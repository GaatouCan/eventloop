#include "actor/service/ServiceShell.h"

namespace uranus::actor {
    ServiceShell::ServiceShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : AbstractActorShell(loop, id) {
    }

    ServiceShell::~ServiceShell() {
    }

    void ServiceShell::SetServiceID(const ServiceID &sid) {
        this->SetAttribute(kServiceIDKey, sid);
    }

    ServiceID ServiceShell::GetServiceID() const {
        return this->Attribute(kServiceIDKey).value_or(kInvalidServiceID);
    }
}
