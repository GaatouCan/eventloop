#pragma once

#include "actor/BaseActor.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/service/ServiceID.h"

#include <common/AttributeKey.h>

namespace uranus::actor::service {

    ACTOR_API extern const common::AttributeKey<ServiceID> kServiceIDKey;

    class ACTOR_API BaseService : public BaseActor {

    public:
        explicit BaseService(ActorContext *ctx);
        ~BaseService() override;

        [[nodiscard]] virtual std::string name() const = 0;

        [[nodiscard]] async::AsyncActorShell::ExecutorAdapter get_executor() const noexcept;
    };
}
