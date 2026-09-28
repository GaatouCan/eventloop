#include "actor/DefaultActorShellPipeline.h"
#include "actor/AbstractActorShell.h"
#include "actor/ActorShellInboundHandler.h"
#include "actor/ActorShellOutboundHandler.h"
#include "actor/GameWorld.h"


namespace uranus::actor {
    DefaultActorShellPipeline::DefaultActorShellPipeline(AbstractActorShell *shell)
        : shell_(shell) {
    }

    DefaultActorShellPipeline::~DefaultActorShellPipeline() = default;

    void DefaultActorShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerType::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(ctx);
    }

    void DefaultActorShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerType::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(ctx);
    }

    void DefaultActorShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerType::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultActorShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerType::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(ctx, e);
    }

    void DefaultActorShellPipeline::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerType::kSend), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    AbstractActorShell *DefaultActorShellPipeline::GetActorShell() const {
        return shell_;
    }

    GameWorld *DefaultActorShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule * DefaultActorShellPipeline::GetModule(const string &name) const {
        return this->GetWorld()->GetModule(name);
    }
}
