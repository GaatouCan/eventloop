#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {

    class ACTOR_API ServiceShell final : public AbstractActorShell<BaseService, ServiceShellHandler> {

    public:
        ServiceShell(GameWorld *world, const ExecutorID &id);
        ~ServiceShell() override;

        void InitialService(const ServiceID &sid, ActorHandle &&handle, const DataAsset *data = nullptr);

        void SetServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID GetServiceID() const;
    };
}

