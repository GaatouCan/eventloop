#pragma once

#include "actor/Package.h"
#include "actor/player/PlayerShellHandler.h"

#include <absl/functional/any_invocable.h>


namespace uranus::actor {

    class PlayerShellHandlerContext;
    class BasePlayer;

    using absl::AnyInvocable;
    using TimePoint = std::chrono::steady_clock::time_point;
    using PackageUnique = Package::PackageUnique;
    using PlayerTimerCallback = AnyInvocable<void(BasePlayer *, TimePoint)>;


    class ACTOR_API PlayerShellOutboundHandler : public virtual PlayerShellHandler {

    public:
        PlayerShellOutboundHandler();
        ~PlayerShellOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual void SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) = 0;

        virtual int32_t CreateTimer(PlayerShellHandlerContext *ctx, PlayerTimerCallback &&cb, int64_t tick, int32_t rate) = 0;
        virtual void CancelTimer(PlayerShellHandlerContext *ctx, int32_t tid) = 0;
    };
}
