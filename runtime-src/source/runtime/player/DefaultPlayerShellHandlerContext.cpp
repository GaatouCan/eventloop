#include "runtime/player/DefaultPlayerShellHandlerContext.h"
#include "runtime/player/DefaultPlayerShellPipeline.h"
#include "runtime/player/PlayerShellInboundHandler.h"
#include "runtime/player/PlayerShellOutboundHandler.h"

namespace uranus::runtime {
    DefaultPlayerShellHandlerContext::DefaultPlayerShellHandlerContext(
        AbstractPipeline<ActorShellHandler> *pipeline,
        const size_t index,
        string name,
        ActorShellHandler *handle
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultPlayerShellHandlerContext::~DefaultPlayerShellHandlerContext() = default;

    DefaultPlayerShellHandlerContext::DefaultPlayerShellHandlerContext(DefaultPlayerShellHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext(std::move(rhs)) {

    }

    DefaultPlayerShellHandlerContext &DefaultPlayerShellHandlerContext::operator=(DefaultPlayerShellHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext::operator=(std::move(rhs));
        }
        return *this;
    }

    void DefaultPlayerShellHandlerContext::FireShellActive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(PlayerShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(next);
    }

    void DefaultPlayerShellHandlerContext::FireShellInactive() {
    }

    void DefaultPlayerShellHandlerContext::FireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
    }

    void DefaultPlayerShellHandlerContext::FireEnvelope(Envelope &&evl) {
    }

    void DefaultPlayerShellHandlerContext::FireExceptionCaught(const exception &e) {
    }

    void DefaultPlayerShellHandlerContext::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
    }

    AbstractActorShell *DefaultPlayerShellHandlerContext::GetActorShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetActorShell();
        }
        return nullptr;
    }

    PlayerShell *DefaultPlayerShellHandlerContext::GetPlayerShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetPlayerShell();
        }
        return nullptr;
    }

    GameWorld *DefaultPlayerShellHandlerContext::GetWorld() const {
        if (const auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetWorld();
        }
        return nullptr;
    }

    ServerModule *DefaultPlayerShellHandlerContext::GetModule(const string &name) const {
        if (const auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetModule(name);
        }
        return nullptr;
    }
}
