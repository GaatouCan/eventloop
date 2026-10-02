#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellPipeline.h"

namespace uranus::actor {
    ServiceShell::ServiceShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : AbstractActorShell(loop, id) {
    }

    ServiceShell::~ServiceShell() = default;

    void ServiceShell::InitialService(const ServiceID &sid, ActorHandle &&handle, const DataAsset *data) {
        SetServiceID(sid);

        InitialActor(std::move(handle), data);

        if (auto *pipeline = dynamic_cast<ServiceShellPipeline *>(GetPipeline())) {
            pipeline->FireShellInitial();
        }
    }

    void ServiceShell::SetServiceID(const ServiceID &sid) {
        SetAttribute(kServiceIDKey, sid);
    }

    ServiceID ServiceShell::GetServiceID() const {
        return Attribute(kServiceIDKey).value_or(kInvalidServiceID);
    }
}
