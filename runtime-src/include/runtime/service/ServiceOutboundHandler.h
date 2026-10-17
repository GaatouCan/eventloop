#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellOutboundHandler.h>


namespace uranus::runtime {

    using actor::ServiceShellHandlerContext;
    using actor::ServiceShellOutboundHandler;
    using actor::Package;
    using PackageUnique = Package::PackageUnique;
    using actor::ServiceTimerCallback;

    class RUNTIME_API ServiceOutboundHandler final : public ServiceShellOutboundHandler {

    public:
        [[nodiscard]] int GetOutboundMask() const override;

        void SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;

        int32_t CreateTimer(ServiceShellHandlerContext *ctx, ServiceTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(ServiceShellHandlerContext *ctx, int32_t tid) override;
    };
}
