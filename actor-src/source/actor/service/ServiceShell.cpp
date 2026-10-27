#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellPipeline.h"
#include "actor/service/DefaultServiceShellPipeline.h"


namespace uranus::actor {
    ServiceShell::ServiceShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultServiceShellPipeline>(this);
    }

    ServiceShell::~ServiceShell() = default;

    void ServiceShell::InitialService(const ServiceID &sid, ActorHandle &&handle, DataAsset *data) {
        SetServiceID(sid);
        InitialActor(std::move(handle));

        if (auto *pipeline = dynamic_cast<ServiceShellPipeline *>(GetPipeline())) {
            pipeline->FireShellInitial(data);
        }
    }

    void ServiceShell::SetServiceID(const ServiceID &sid) {
        SetAttribute(kServiceIDKey, sid);
    }

    ServiceID ServiceShell::GetServiceID() const {
        return Attribute(kServiceIDKey).value_or(kInvalidServiceID);
    }

    ServiceShell *ServiceShell::GetServiceShell() const {
        return nullptr;
    }

    BaseService *ServiceShell::GetService() const {
        return dynamic_cast<BaseService *>(this->GetActor());
    }
}
