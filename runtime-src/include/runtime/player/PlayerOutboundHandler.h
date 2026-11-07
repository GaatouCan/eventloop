#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerShellOutboundHandler.h>

namespace uranus::runtime {

    using actor::PlayerShellOutboundHandler;
    using actor::Package;
    using actor::ActorShellHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API PlayerOutboundHandler final : public PlayerShellOutboundHandler {
    public:
        [[nodiscard]] int GetOutboundMask() const override;

        void SendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;
    };
}
