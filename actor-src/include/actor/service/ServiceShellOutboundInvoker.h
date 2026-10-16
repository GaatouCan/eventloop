#pragma once

#include "actor/ActorShellOutboundInvoker.h"

#include <absl/functional/any_invocable.h>


namespace uranus::actor {

    class ServiceShell;
    class BaseService;

    using absl::AnyInvocable;
    using TimePoint = std::chrono::steady_clock::time_point;
    using ServiceTimerCallback = AnyInvocable<void(BaseService *, TimePoint)>;


    class ACTOR_API ServiceShellOutboundInvoker : public virtual ActorShellOutboundInvoker {

    public:
        ServiceShellOutboundInvoker();
        ~ServiceShellOutboundInvoker() override;

        [[nodiscard]] virtual ServiceShell *GetServiceShell() const = 0;
        [[nodiscard]] virtual BaseService *GetService() const = 0;

        virtual int32_t CreateTimer(ServiceTimerCallback &&cb, int64_t tick, int64_t rate) = 0;
        virtual void CancelTimer(int32_t tid) = 0;
    };
}
