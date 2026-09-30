#include "actor/DefaultActorShellHandlerContext.h"
#include "actor/AbstractActorShell.h"
#include "actor/ActorShellInboundHandler.h"
#include "actor/ActorShellOutboundHandler.h"
#include "actor/DefaultActorShellPipeline.h"
#include "actor/GameWorld.h"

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
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultActorShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(next);
    }

    void DefaultActorShellHandlerContext::FireShellInactive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultActorShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(next);
    }

    void DefaultActorShellHandlerContext::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultActorShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(next, std::move(evl));
    }

    void DefaultActorShellHandlerContext::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultActorShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(next, e);
    }

    void DefaultActorShellHandlerContext::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSend));
        if (raw == nullptr)
            return;

        auto *next = dynamic_cast<DefaultActorShellHandlerContext *>(raw);
        if (next == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(next->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(next, flag, target, std::move(pkg));
    }

    AbstractActorShell *DefaultActorShellHandlerContext::GetActorShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultActorShellPipeline *>(GetPipeline())) {
            return pipeline->GetActorShell();
        }
        return nullptr;
    }

    BaseActor *DefaultActorShellHandlerContext::GetActor() const {
        if (const auto *pipeline = dynamic_cast<DefaultActorShellPipeline *>(GetPipeline())) {
            return pipeline->GetActor();
        }
        return nullptr;
    }

    GameWorld *DefaultActorShellHandlerContext::GetWorld() const {
        if (const auto *pipeline = dynamic_cast<DefaultActorShellPipeline *>(GetPipeline())) {
            return pipeline->GetWorld();
        }
        return nullptr;
    }

    ServerModule *DefaultActorShellHandlerContext::GetModule(const string &name) const {
        if (const auto *world = this->GetWorld()) {
            return world->GetModule(name);
        }
        return nullptr;
    }
}
