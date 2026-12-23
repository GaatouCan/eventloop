#include "runtime/service/AbstractService.h"
#include "runtime/service/SerivcePackageInboundHandler.h"

#include <actor/service/ServiceShell.h>
#include <actor/service/ServiceShellHandlerContext.h>


namespace uranus::runtime {

    using actor::service::ServiceShellHandlerMask;
    using actor::service::ServiceShellHandlerContext;
    using actor::EnvelopeFlag;
    using actor::EnvelopeType;

    void ServicePackageInboundHandler::handleEnvelope(ActorShellHandlerContext *ctx, Envelope &&evl) {
        auto *shell = dynamic_cast<ServiceShellHandlerContext *>(ctx)->getServiceShell();
        if (shell == nullptr)
            return;

        auto *ser = shell->getService();
        if (ser == nullptr)
            return;

        if (!shell->hasAttr(kServiceLoadCompleted)) {
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        switch (evl.type) {
            case EnvelopeType::kRepeated: {
                ser->onTick(evl.source);
            }
            break;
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

                        auto res = ser->onRequest(evl.flag, evl.source, pkg->get());
                        shell->sendResponse(flag, from, sess, std::move(res));
                    }
                }
            }
            break;
            default: {
                ctx->fireEnvelope(std::move(evl));
            }
            break;
        }
    }
}
