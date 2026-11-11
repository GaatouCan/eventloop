#include "actor/service/ServiceShell.h"
#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShellPipeline.h"

namespace uranus::actor::service {

    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;

    ServiceShell::ServiceShell(GameWorld *world)
        : AbstractActorShell(world) {
        setPipeline<DefaultServiceShellPipeline>(this);
    }

    ServiceShell::~ServiceShell() = default;

    void ServiceShell::initial(const ServiceID &sid, ActorHandle &&handle, DataAsset *data) {
        if (auto expected = State::kCreated; !state_.compare_exchange_strong(
            expected,
            State::kInitial,
            memory_order_relaxed,
            memory_order_relaxed
        )) {
            return;
        }

        setActor(std::move(handle));
        setServiceID(sid);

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
