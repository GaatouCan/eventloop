#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerShellOutboundHandler.h>

namespace uranus::runtime {

    using actor::PlayerShellOutboundHandler;
    using actor::Package;
    using actor::PlayerShellHandlerContext;
    using actor::PlayerTimerCallback;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API PlayerOutboundHandler final : public PlayerShellOutboundHandler {
    public:
        [[nodiscard]] int GetOutboundMask() const override;

        void SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;

        int32_t CreateTimer(PlayerShellHandlerContext *ctx, PlayerTimerCallback &&cb, int64_t tick,int32_t rate) override;
        void CancelTimer(PlayerShellHandlerContext *ctx, int32_t tid) override;
    };
}
