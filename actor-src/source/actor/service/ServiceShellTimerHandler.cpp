#include "actor/service/ServiceShellTimerHandler.h"

#include "DataAsset.h"

#include "actor/service/ServiceShellHandlerContext.h"
#include "actor/service/ServiceShell.h"

namespace uranus::actor {
    int ServiceShellTimerHandler::GetInboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kReceived);
    }

    int ServiceShellTimerHandler::GetOutboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kCreateTimer) |
               static_cast<int>(ServiceShellHandlerMask::kCancelTimer);
    }

    void ServiceShellTimerHandler::OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) {
    }

    void ServiceShellTimerHandler::OnShellActive(ServiceShellHandlerContext *ctx) {
    }

    void ServiceShellTimerHandler::OnShellInactive(ServiceShellHandlerContext *ctx) {
    }

    void ServiceShellTimerHandler::OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) {
        if (evl.type != EnvelopeType::kTimer) {
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        auto *shell = ctx->GetServiceShell();
        if (shell == nullptr)
            return;

        const auto tp = steady_clock::time_point(steady_clock::duration(evl.extend));
        const auto id = static_cast<int32_t>(evl.source);

        if (const auto it = timer_map_.find(id); it != timer_map_.end()) {
            auto &timer = it->second;
            auto *plr = ctx->GetService();
            std::invoke(timer.cb, plr, tp);

            if (timer.rate >= 0) {
                shell->Timeout(timer.rate, id);
                return;
            }

            timer_map_.erase(it);
        }

        timer_id_alloc_.RecycleID(id);
    }

    void ServiceShellTimerHandler::OnExceptionCaught(ServiceShellHandlerContext *ctx, const exception &e) {
    }

    void ServiceShellTimerHandler::SendPackage(ServiceShellHandlerContext *ctx, int flag, int64_t target, PackageUnique &&pkg) {
    }

    int32_t ServiceShellTimerHandler::CreateTimer(
        ServiceShellHandlerContext *ctx,
        ServiceTimerCallback &&cb,
        const int64_t tick,
        const int32_t rate
    ) {
        auto *shell = ctx->GetServiceShell();
        if (shell == nullptr)
            return -1;

        const int32_t id = timer_id_alloc_.AcquireID();
        RepeatedTimer timer{
            .id = id,
            .rate = rate,
            .cb = std::move(cb)
        };

        timer_map_.insert_or_assign(id, std::move(timer));
        shell->Timeout(tick, id);

        return id;
    }

    void ServiceShellTimerHandler::CancelTimer(ServiceShellHandlerContext *ctx, const int32_t tid) {
        timer_map_.erase(tid);
    }
}
