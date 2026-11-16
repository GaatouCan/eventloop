#pragma once

#include "runtime/runtime.export.h"

#include <actor/player/PlayerShellOutboundHandler.h>


namespace uranus::runtime {

    using actor::player::PlayerShellOutboundHandler;
    using actor::Package;
    using actor::ActorShellHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class RUNTIME_API PlayerOutboundHandler final : public PlayerShellOutboundHandler {
    public:
        [[nodiscard]] int getOutboundMask() const override;

        void sendPackage(ActorShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;
        void sendRequest(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(ActorShellHandlerContext *ctx, int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
    };
}
