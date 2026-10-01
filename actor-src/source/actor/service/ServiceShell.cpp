#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellPipeline.h"

namespace uranus::actor {
    ServiceShell::ServiceShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : AbstractActorShell(loop, id) {
    }

    ServiceShell::~ServiceShell() {
    }

    void ServiceShell::InitialService(const ServiceID &sid, ActorHandle &&handle, const DataAsset *data) {
        SetServiceID(sid);

        InitialActor(std::move(handle), data);
        dynamic_cast<ServiceShellPipeline *>(GetPipeline())->FireShellInitial();
    }

    void ServiceShell::SetServiceID(const ServiceID &sid) {
        this->SetAttribute(kServiceIDKey, sid);
    }

    ServiceID ServiceShell::GetServiceID() const {
        return this->Attribute(kServiceIDKey).value_or(kInvalidServiceID);
    }
}
