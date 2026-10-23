#include "actor/service/AbstractService.h"
#include "actor/service/ServiceShell.h"
#include "actor/player/PlayerID.h"

namespace uranus::actor {
    AbstractService::AbstractService(ServiceShell *shell)
        : BaseService(shell) {
    }

    AbstractService::~AbstractService() {
    }

    ServiceID AbstractService::GetServiceID() const {
        if (const auto *shell = dynamic_cast<ServiceShell *>(GetActorContext())) {
            return shell->GetServiceID();
        }
        return kInvalidServiceID;
    }

    void AbstractService::SendToClient(const PlayerID pid, PackageUnique &&pkg) const {
        constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromService) | static_cast<int>(EnvelopeFlag::kToClient);
        GetActorContext()->SendPackage(kFlag, pid, std::move(pkg));
    }

    void AbstractService::SendToPlayer(const PlayerID pid, PackageUnique &&pkg) const {
        constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromService) | static_cast<int>(EnvelopeFlag::kToPlayer);
        GetActorContext()->SendPackage(kFlag, pid, std::move(pkg));
    }

    void AbstractService::SendToService(const ServiceID sid, PackageUnique &&pkg) const {
        constexpr auto kFlag = static_cast<int>(EnvelopeFlag::kFromService) | static_cast<int>(EnvelopeFlag::kToService);
        GetActorContext()->SendPackage(kFlag, sid, std::move(pkg));
    }
}
