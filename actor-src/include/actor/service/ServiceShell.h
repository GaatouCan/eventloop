#pragma once

#include "actor/BaseService.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/service/ServiceShellOutboundInvoker.h"

namespace uranus::actor {

    class ACTOR_API ServiceShell final : public async::AsyncActorShell, public ServiceShellOutboundInvoker {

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

