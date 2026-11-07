#pragma once

#include "actor/ActorShellHandler.h"
#include "actor/Package.h"

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class ActorShellHandlerContext;

    class ACTOR_API ActorShellOutboundHandler : public virtual ActorShellHandler {

    public:
        ActorShellOutboundHandler();
        ~ActorShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
        virtual void SendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
        virtual void SendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique&& pkg) = 0;
    };
}
