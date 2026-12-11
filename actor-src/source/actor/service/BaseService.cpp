#include "actor/service/BaseService.h"

namespace uranus::actor::service {

    const common::AttributeKey<ServiceID> kServiceIDKey;

    BaseService::BaseService(ActorContext *ctx)
        : BaseActor(ctx) {
    }

    BaseService::~BaseService() = default;

    async::AsyncActorShell::ExecutorAdapter BaseService::get_executor() const noexcept {
        auto *shell = dynamic_cast<async::AsyncActorShell *>(this->getContext());
        return shell->get_executor();
    }
}
