#include "actor/service/ServiceShell.h"
#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShellPipeline.h"

namespace uranus::actor::service {

    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    ServiceShell::ServiceShell(GameWorld *world, const ExecutorID &eid)
        : AbstractActorShell(world, eid) {
        setPipeline<DefaultServiceShellPipeline>(this);
    }

    ServiceShell::~ServiceShell() = default;

    void ServiceShell::initialService(const ServiceID &sid, ActorHandle &&handle, DataAsset *data) {
        setServiceID(sid);
        initialActor(std::move(handle));

        if (auto *p = dynamic_cast<ServiceShellPipeline *>(pipeline())) {
            p->fireServiceInitial(data);
        }
    }

    void ServiceShell::setServiceID(const ServiceID &sid) {
        setAttr(kServiceIDKey, sid);
    }

    ServiceID ServiceShell::getServiceID() const {
        return attr(kServiceIDKey).value_or(kInvalidServiceID);
    }

    ServiceShell *ServiceShell::getServiceShell() const {
        return nullptr;
    }

    BaseService *ServiceShell::getService() const {
        return dynamic_cast<BaseService *>(getActor());
    }
}
