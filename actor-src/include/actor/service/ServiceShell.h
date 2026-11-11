#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/service/BaseService.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor::service {

    class ACTOR_API ServiceShell final : public AbstractActorShell, public ServiceShellOutboundInvoker {

    public:
        explicit ServiceShell(GameWorld *world);
        ~ServiceShell() override;

        void initial(const ServiceID &sid, ActorHandle &&handle, DataAsset *data = nullptr);

        void setServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID getServiceID() const;

        [[nodiscard]] ServiceShell *getServiceShell() const override;
        [[nodiscard]] BaseService *getService() const override;
    };
}

