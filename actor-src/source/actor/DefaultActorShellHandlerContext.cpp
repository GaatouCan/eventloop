#include "actor/DefaultActorShellHandlerContext.h"
#include "actor/DefaultActorShellPipeline.h"

namespace uranus::actor {
    DefaultActorShellHandlerContext::DefaultActorShellHandlerContext(
        AbstractPipeline<ActorShellHandler> *pipeline,
        const size_t index,
        string name,
        ActorShellHandler *handle
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultActorShellHandlerContext::~DefaultActorShellHandlerContext() = default;

    DefaultActorShellHandlerContext::DefaultActorShellHandlerContext(DefaultActorShellHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext(std::move(rhs)) {
    }

    DefaultActorShellHandlerContext &DefaultActorShellHandlerContext::operator=(DefaultActorShellHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext::operator=(std::move(rhs));
        }
        return *this;
    }

    void DefaultActorShellHandlerContext::FireShellActive() {
    }

    void DefaultActorShellHandlerContext::FireShellInactive() {
    }

    void DefaultActorShellHandlerContext::FireEnvelope(Envelope &&evl) {
    }

    void DefaultActorShellHandlerContext::FireExceptionCaught(const exception &e) {
    }

    void DefaultActorShellHandlerContext::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
    }

    AbstractActorShell *DefaultActorShellHandlerContext::GetActorShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultActorShellPipeline *>(GetPipeline())) {
            return pipeline->GetActorShell();
        }
        return nullptr;
    }
}
