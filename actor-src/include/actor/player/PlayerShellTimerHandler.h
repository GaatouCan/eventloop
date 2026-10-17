#pragma once

#include "actor/BasePlayer.h"
#include "actor/CallbackTimerHandler.h"
#include "actor/player/PlayerShellDeluxeHandler.h"

namespace uranus::actor {

    class ACTOR_API PlayerShellTimerHandler final : public PlayerShellDeluxeHandler, public CallbackTimerHandler<BasePlayer> {

    public:
        [[nodiscard]] int GetInboundMask() const override;
        [[nodiscard]] int GetOutboundMask() const override;

        void OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) override;

        void OnPlayerInitial(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch, DataAsset *data) override;

        void OnShellActive(PlayerShellHandlerContext *ctx) override;
        void OnShellInactive(PlayerShellHandlerContext *ctx) override;

        void OnChannelRebind(PlayerShellHandlerContext *ctx, const shared_ptr<PlayerChannel> &ch) override;

        void OnExceptionCaught(PlayerShellHandlerContext *ctx, const exception &e) override;

        void SendPackage(PlayerShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;

        int32_t CreateTimer(PlayerShellHandlerContext *ctx, PlayerTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(PlayerShellHandlerContext *ctx, int32_t tid) override;
    };
}
