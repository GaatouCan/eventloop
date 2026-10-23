#pragma once

#include "actor/Package.h"
#include "actor/service/ServiceShellHandler.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class ServiceShellHandlerContext;

    class ACTOR_API ServiceShellOutboundHandler : public virtual ServiceShellHandler {

    public:
        ServiceShellOutboundHandler();
        ~ServiceShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
    };
}
