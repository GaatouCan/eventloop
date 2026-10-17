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

    void ServiceInboundHandler::OnServiceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) {
        if (auto *ser = ctx->GetService()) {
            ser->OnInitial(data);
        }
    }

    void ServiceInboundHandler::OnShellActive(ServiceShellHandlerContext *ctx) {
        if (auto *ser = ctx->GetService()) {
            ser->OnStart();
        }
    }

    void ServiceInboundHandler::OnShellInactive(ServiceShellHandlerContext *ctx) {
        if (auto *ser = ctx->GetService()) {
            ser->OnTerminate();
        }
    }

    void ServiceInboundHandler::OnHandleEnvelope(ServiceShellHandlerContext *ctx, Envelope &&evl) {
        auto *ser = ctx->GetService();
        if (ser == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kPackage: {
                ser->OnPackage(evl.flag, evl.source, evl.package.get());
            }
            break;
            case EnvelopeType::kRequest: {
                // TODO
            }
            break;
            case EnvelopeType::kResponse: {
                // TODO
            }
            break;
            default: break;
        }
    }

    void ServiceInboundHandler::OnExceptionCaught(ServiceShellHandlerContext *ctx, const std::exception &e) {
        const auto *shell = ctx->GetServiceShell();
        if (const auto sid = shell->GetServiceID()) {
            SPDLOG_CRITICAL("ServiceShell[{}] has caught exception: {}", sid, e.what());
            return;
        }

        SPDLOG_CRITICAL("ServiceShell[{:p}] has caught exception: {}", static_cast<const void *>(shell), e.what());
    }
}
