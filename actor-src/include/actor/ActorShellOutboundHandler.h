#pragma once

#include "ActorShellHandler.h"
#include "Package.h"

namespace uranus::actor {

    class ActorShellHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class ACTOR_API ActorShellOutboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellOutboundHandler();
        ~ActorShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
    };
}
