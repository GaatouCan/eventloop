#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/BaseService.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {

    class ACTOR_API ServiceShell final : public AbstractActorShell<BaseService, ServiceShellHandler> {

    public:
        inline static const auto kServiceIDKey = AttributeKey<ServiceID>();

        ServiceShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id);
        ~ServiceShell() override;

        void InitialService(const ServiceID &sid, ActorHandle &&handle, const DataAsset *data);

        void SetServiceID(const ServiceID &sid);
        [[nodiscard]] ServiceID GetServiceID() const;
    };
}

