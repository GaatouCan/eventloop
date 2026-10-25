#pragma once

#include "actor/CoroutineActorShell.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor {

    class ACTOR_API ServiceShell final : public CoroutineActorShell<BaseService, ServiceShellHandler>, public ServiceShellOutboundInvoker {

    public:
        ServiceShell(GameWorld *world, const ExecutorID &id);
        ~ServiceShell() override;

        void InitialService(const ServiceID &sid, ActorHandle &&handle, DataAsset *data = nullptr);

        void SetServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID GetServiceID() const;

        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] BaseService *GetService() const override;
    };
}

