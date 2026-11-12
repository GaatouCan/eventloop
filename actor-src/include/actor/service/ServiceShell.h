#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/service/BaseService.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor::service {

    class ACTOR_API ServiceShell final : public AbstractActorShell, public ServiceShellOutboundInvoker {

    public:
        ServiceShell() = delete;

        ServiceShell(GameWorld *world, const ExecutorID &eid);
        ~ServiceShell() override;

        DISABLE_COPY_MOVE(ServiceShell)

        void initialService(const ServiceID &sid, ActorHandle &&handle, DataAsset *data = nullptr);

        void setServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID getServiceID() const;

        [[nodiscard]] ServiceShell *getServiceShell() const override;
        [[nodiscard]] BaseService *getService() const override;
    };
}

