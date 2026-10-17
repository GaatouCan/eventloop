#pragma once

#include "actor/Package.h"
#include "actor/service/ServiceShellHandler.h"

#include <absl/functional/any_invocable.h>


namespace uranus::actor {

    class ServiceShellHandlerContext;
    class BaseService;

    using absl::AnyInvocable;
    using TimePoint = std::chrono::steady_clock::time_point;
    using PackageUnique = Package::PackageUnique;
    using ServiceTimerCallback = AnyInvocable<void(BaseService *, TimePoint)>;

    class ACTOR_API ServiceShellOutboundHandler : public virtual ServiceShellHandler {

    public:
        ServiceShellOutboundHandler();
        ~ServiceShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;

        virtual int32_t CreateTimer(ServiceShellHandlerContext *ctx, ServiceTimerCallback &&cb, int64_t tick, int32_t rate) = 0;
        virtual void CancelTimer(ServiceShellHandlerContext *ctx, int32_t tid) = 0;
    };
}
