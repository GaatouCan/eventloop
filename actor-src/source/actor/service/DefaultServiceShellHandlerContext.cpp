#include "actor/service/DefaultServiceShellHandlerContext.h"

namespace uranus::actor {
    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(
        AbstractPipeline<ServiceShellHandler> *pipeline,
        const size_t index,
        string name,
        ServiceShellHandler *handle
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultServiceShellHandlerContext::~DefaultServiceShellHandlerContext() {
    }

    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(DefaultServiceShellHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext(std::move(rhs)) {
    }

    DefaultServiceShellHandlerContext &DefaultServiceShellHandlerContext::operator=(DefaultServiceShellHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext::operator=(std::move(rhs));
        }
        return *this;
    }

    void DefaultServiceShellHandlerContext::FireShellInitial() {
    }

    void DefaultServiceShellHandlerContext::FireShellActive() {
    }

    void DefaultServiceShellHandlerContext::FireShellInactive() {
    }

    void DefaultServiceShellHandlerContext::FireEnvelope(Envelope &&evl) {
    }

    void DefaultServiceShellHandlerContext::FireExceptionCaught(const exception &e) {
    }

    AbstractActorShell<BaseService, ServiceShellHandler> *DefaultServiceShellHandlerContext::GetActorShell() const {
    }

    ServiceShell *DefaultServiceShellHandlerContext::GetServiceShell() const {
    }

    GameWorld *DefaultServiceShellHandlerContext::GetWorld() const {
    }

    ServerModule *DefaultServiceShellHandlerContext::GetModule(const string &name) const {
    }

    void DefaultServiceShellHandlerContext::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
    }
};
