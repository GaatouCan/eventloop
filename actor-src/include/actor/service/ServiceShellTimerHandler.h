#pragma once

#include "actor/service/ServiceShellDeluxeHandler.h"

#include <absl/container/flat_hash_map.h>
#include <common/IdentAllocator.h>


namespace uranus::actor {

    using absl::flat_hash_map;

    class ACTOR_API ServiceShellTimerHandler final : public ServiceShellDeluxeHandler {

        struct RepeatedTimer final {
            int32_t id;
            int32_t rate;
            ServiceTimerCallback cb;
        };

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

    private:
        IdentAllocator<int32_t, false> timer_id_alloc_;
        flat_hash_map<int32_t, RepeatedTimer> timer_map_;
    };
}
