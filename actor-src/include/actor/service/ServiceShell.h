#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/service/BaseService.h"
#include "actor/service/ServiceShellOutboundInvoker.h"


namespace uranus::actor::service {

    using async::AsyncActorShell;

    class ACTOR_API ServiceShell final : public AsyncActorShell, public ServiceShellOutboundInvoker {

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

