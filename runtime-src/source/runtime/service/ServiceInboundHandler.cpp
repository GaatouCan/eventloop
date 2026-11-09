#include "runtime/service/SerivceInboundHandler.h"

#include <actor/service/ServiceShell.h>
#include <actor/service/ServiceShellHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {
    using actor::ServiceShellHandlerMask;
    using actor::EnvelopeFlag;
    using actor::EnvelopeType;

    int ServiceInboundHandler::GetInboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kInitial) |
               static_cast<int>(ServiceShellHandlerMask::kActive) |
               static_cast<int>(ServiceShellHandlerMask::kInactive) |
               static_cast<int>(ServiceShellHandlerMask::kReceived) |
               static_cast<int>(ServiceShellHandlerMask::kException);
    }

    void ServiceInboundHandler::OnServiceInitial(ServiceShellHandlerContext *ctx, const DataAsset *data) {
        if (auto *ser = ctx->GetService()) {
            ser->OnInitial(data);
        }
    }

    void ServiceInboundHandler::OnShellActive(ActorShellHandlerContext *ctx) {
        if (auto *ser = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetService()) {
            ser->OnStart();
        }
    }

    void ServiceInboundHandler::OnShellInactive(ActorShellHandlerContext *ctx) {
        if (auto *ser = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetService()) {
            ser->OnTerminate();
        }
    }

    void ServiceInboundHandler::OnHandleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetServiceShell();
        if (shell == nullptr)
            return;

        auto *ser = shell->GetService();
        if (ser == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kPackage: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    ser->OnPackage(evl.flag, evl.source, pkg->get());
                }
            }
            break;
            case EnvelopeType::kRequest: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    int flag = 0;
                    if ((evl.flag & static_cast<int>(EnvelopeFlag::kFromPlayer)) != 0)
                        flag = static_cast<int>(EnvelopeFlag::kToPlayer);
                    else if ((evl.flag & static_cast<int>(EnvelopeFlag::kFromService)) != 0)
                        flag = static_cast<int>(EnvelopeFlag::kToService);

                    if (flag != 0) {
                        const auto from = evl.source;
                        const auto sess = evl.extend;
                        const auto tick = static_cast<uint32_t>(evl.tick);

                        auto res = ser->OnRequest(evl.flag, evl.source, pkg->get());
                        shell->SendResponse(flag, from, sess, tick, std::move(res));
                    }
                }
            }
            break;
            default: break;
        }
    }

    void ServiceInboundHandler::OnExceptionCaught(ActorShellHandlerContext *ctx, const std::exception &e) {
        const auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->GetServiceShell();
        if (const auto sid = shell->GetServiceID()) {
            SPDLOG_CRITICAL("ServiceShell[{}] has caught exception: {}", sid, e.what());
            return;
        }

        SPDLOG_CRITICAL("ServiceShell[{:p}] has caught exception: {}", static_cast<const void *>(shell), e.what());
    }
}
