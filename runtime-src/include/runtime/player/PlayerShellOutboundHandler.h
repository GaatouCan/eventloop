#pragma once

#include "PlayerShellHandler.h"

#include <actor/Package.h>

namespace uranus::runtime {

    using PackageUnique = actor::Package::PackageUnique;

    class PlayerShellHandlerContext;

    class RUNTIME_API PlayerShellOutboundHandler : public PlayerShellHandler {

    public:
        PlayerShellOutboundHandler();
        ~PlayerShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;
    };
}
