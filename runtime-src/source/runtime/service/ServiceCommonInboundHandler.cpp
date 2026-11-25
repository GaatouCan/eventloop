#include "runtime/service/SerivceCommonInboundHandler.h"

#include <actor/service/ServiceShell.h>
#include <actor/service/ServiceShellHandlerContext.h>

#include <spdlog/spdlog.h>

namespace uranus::runtime {
    
    using actor::service::ServiceShellHandlerMask;
    using actor::EnvelopeFlag;
    using actor::EnvelopeType;

    int ServiceCommonInboundHandler::getInboundMask() const {
        return static_cast<int>(ServiceShellHandlerMask::kInitial) |
               static_cast<int>(ServiceShellHandlerMask::kActive) |
               static_cast<int>(ServiceShellHandlerMask::kInactive) |
               static_cast<int>(ServiceShellHandlerMask::kReceived) |
               static_cast<int>(ServiceShellHandlerMask::kErrorCode) |
               static_cast<int>(ServiceShellHandlerMask::kException);
    }

    void ServiceCommonInboundHandler::serviceInitial(ServiceShellHandlerContext *ctx, DataAsset *data) {
        if (auto *ser = ctx->getService()) {
            ser->onInitial(data);
        }
    }

    void ServiceCommonInboundHandler::actorShellActive(ActorShellHandlerContext *ctx) {
        if (auto *ser = dynamic_cast<ServiceShellHandlerContext *>(ctx)->getService()) {
            ser->onStart();
        }
    }

    void ServiceCommonInboundHandler::actorShellInactive(ActorShellHandlerContext *ctx) {
        if (auto *ser = dynamic_cast<ServiceShellHandlerContext *>(ctx)->getService()) {
            ser->onTerminate();
        }
    }

    void ServiceCommonInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->getServiceShell();
        if (shell == nullptr)
            return;

        auto *ser = shell->getService();
        if (ser == nullptr)
            return;

        switch (evl.type) {
            case EnvelopeType::kPackage: {
                if (const auto *pkg = std::get_if<PackageUnique>(&evl.payload)) {
                    ser->onPackage(evl.flag, evl.source, pkg->get());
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
                        // const auto tick = static_cast<uint32_t>(evl.tick);

                        auto res = ser->onRequest(evl.flag, evl.source, pkg->get());
                        shell->sendResponse(flag, from, sess, std::move(res));
                    }
                }
            }
            break;
            default: break;
        }
    }

    void ServiceCommonInboundHandler::handleErrorCode(ActorShellHandlerContext *ctx, std::error_code ec) {
    }

    void ServiceCommonInboundHandler::caughtException(ActorShellHandlerContext *ctx, const std::exception &e) {
        const auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->getServiceShell();
        if (const auto sid = shell->getServiceID()) {
            SPDLOG_CRITICAL("ServiceShell[{}] has caught exception: {}", sid, e.what());
            return;
        }

        SPDLOG_CRITICAL("ServiceShell[{:p}] has caught exception: {}", static_cast<const void *>(shell), e.what());
    }
}
