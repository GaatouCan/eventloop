#include "runtime/service/AbstractService.h"
#include <actor/ActorContext.h>
#include <actor/Envelope.h>
#include <actor/service/ServiceShell.h>

namespace uranus::runtime {

    using actor::EnvelopeFlag;
    using actor::service::ServiceShell;

    const common::AttributeKey<bool> kServiceLoadCompleted;

    AbstractService::AbstractService(ActorContext *ctx)
        : BaseService(ctx) {
    }

    AbstractService::~AbstractService() = default;

    ServiceID AbstractService::getServiceID() const {
        if (const auto *shell = dynamic_cast<ServiceShell *>(getContext())) {
            return shell->getServiceID();
        }
        return actor::service::kInvalidServiceID;
    }

    void AbstractService::sendToService(const ServiceID &sid, PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromService | (int)EnvelopeFlag::kToService;
        getContext()->sendPackage(kFlag, sid, std::move(pkg));
    }

    void AbstractService::sendToPlayer(const PlayerID &pid, PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromService | (int)EnvelopeFlag::kToPlayer;
        getContext()->sendPackage(kFlag, pid, std::move(pkg));
    }

    void AbstractService::sendToClient(const PlayerID &pid, PackageUnique &&pkg) const {
        constexpr static auto kFlag = (int)EnvelopeFlag::kFromService | (int)EnvelopeFlag::kToClient;
        getContext()->sendPackage(kFlag, pid, std::move(pkg));
    }
}
