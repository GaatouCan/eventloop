#pragma once

#include "actor/BaseService.h"
#include "actor/CallbackTimerHandler.h"
#include "actor/service/ServiceShellDeluxeHandler.h"


namespace uranus::actor {

    class ACTOR_API ServiceShellTimerHandler final : public ServiceShellDeluxeHandler, public CallbackTimerHandler<BaseService> {

    public:
        [[nodiscard]] int GetInboundMask() const override;
        [[nodiscard]] int GetOutboundMask() const override;

        void OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) override;

        void OnShellActive(ServiceShellHandlerContext *ctx) override;
        void OnShellInactive(ServiceShellHandlerContext *ctx) override;

        void OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) override;

        void OnExceptionCaught(ServiceShellHandlerContext *ctx, const exception &e) override;

        void SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) override;

        int32_t CreateTimer(ServiceShellHandlerContext *ctx, ServiceTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(ServiceShellHandlerContext *ctx, int32_t tid) override;
    };
}
