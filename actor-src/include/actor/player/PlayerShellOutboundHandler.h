#pragma once

#include "actor/Package.h"
#include "actor/player/PlayerShellHandler.h"


namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    class PlayerShellHandlerContext;

    class ACTOR_API PlayerShellOutboundHandler : public virtual PlayerShellHandler {

    public:
        PlayerShellOutboundHandler();
        ~PlayerShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
        virtual void SendRequest(PlayerShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
        virtual void SendResponse(PlayerShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique&& pkg) = 0;
    };
}
