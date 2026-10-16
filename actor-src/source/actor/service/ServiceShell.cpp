#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellPipeline.h"
#include "service/DefaultServiceShellPipeline.h"


namespace uranus::actor {
    ServiceShell::ServiceShell(GameWorld *world, const ExecutorID &id)
        : AbstractActorShell(world, id) {
        SetPipeline<DefaultServiceShellPipeline>(this);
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

    ServiceShell *ServiceShell::GetServiceShell() const {
        return nullptr;
    }

    BaseService *ServiceShell::GetService() const {
        return this->GetActor();
    }

    int32_t ServiceShell::CreateTimer(ServiceTimerCallback &&cb, const int64_t tick, const int32_t rate) {
        if (auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(GetPipeline())) {
            return pipeline->CreateTimer(std::move(cb), tick, rate);
        }
        return -1;
    }

    void ServiceShell::CancelTimer(const int32_t tid) {
        if (auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(GetPipeline())) {
            pipeline->CancelTimer(tid);
        }
    }
}
