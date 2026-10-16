#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor {

    class ACTOR_API ServiceShell final : public AbstractActorShell<BaseService, ServiceShellHandler>, public ServiceShellOutboundInvoker {

    public:
        ServiceShell(GameWorld *world, const ExecutorID &id);
        ~ServiceShell() override;

        void InitialService(const ServiceID &sid, ActorHandle &&handle, const DataAsset *data = nullptr);

        void SetServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID GetServiceID() const;

        [[nodiscard]] ServiceShell *GetServiceShell() const override;
        [[nodiscard]] BaseService *GetService() const override;

        int32_t CreateTimer(ServiceTimerCallback &&cb, int64_t tick, int64_t rate) override;
        void CancelTimer(int32_t tid) override;
    };
}

