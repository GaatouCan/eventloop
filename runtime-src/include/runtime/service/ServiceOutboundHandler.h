#pragma once

#include "runtime/runtime.export.h"

#include <actor/service/ServiceShellOutboundHandler.h>


namespace uranus::runtime {

    using actor::ServiceShellHandlerContext;
    using actor::ActorShellHandlerContext;
    using actor::ServiceShellOutboundHandler;
    using actor::Package;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API ServiceOutboundHandler final : public ServiceShellOutboundHandler {

    public:
        [[nodiscard]] int GetOutboundMask() const override;

        void SendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;
    };
}
