#pragma once

#include "actor/player/PlayerShellDeluxeHandler.h"

#include <absl/container/flat_hash_map.h>
#include <common/IdentAllocator.h>

namespace uranus::actor {

    using absl::flat_hash_map;

    class ACTOR_API PlayerShellTimerHandler : public PlayerShellDeluxeHandler {

        struct RepeatedTimer final {
            int32_t id;
            int32_t rate;
            PlayerTimerCallback cb;
        };

    public:
        [[nodiscard]] int GetInboundMask() const override;
        [[nodiscard]] int GetOutboundMask() const override;

        void OnHandleEnvelope(PlayerShellHandlerContext *ctx, Envelope &&evl) override;

        int32_t CreateTimer(PlayerShellHandlerContext *ctx, PlayerTimerCallback &&cb, int64_t tick, int32_t rate) override;
        void CancelTimer(PlayerShellHandlerContext *ctx, int32_t tid) override;

    private:
        IdentAllocator<int32_t, false> timer_id_alloc_;
        flat_hash_map<int32_t, RepeatedTimer> timer_map_;
    };
}
