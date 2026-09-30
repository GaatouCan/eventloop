#include "runtime/player/DefaultPlayerShellPipeline.h"
#include "runtime/player/PlayerShell.h"
#include "runtime/player/PlayerShellHandler.h"
#include "runtime/player/PlayerShellInboundHandler.h"
#include "runtime/player/PlayerShellOutboundHandler.h"

namespace uranus::runtime {
    DefaultPlayerShellPipeline::DefaultPlayerShellPipeline(PlayerShell *shell)
        : shell_(shell) {

    }

    DefaultPlayerShellPipeline::~DefaultPlayerShellPipeline() = default;

    void DefaultPlayerShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(ctx);
    }

    void DefaultPlayerShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(ctx);
    }

    void DefaultPlayerShellPipeline::FireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kRebind), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnChannelRebind(ctx, ch);
    }

    void DefaultPlayerShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(ctx, e);
    }

    AbstractActorShell *DefaultPlayerShellPipeline::GetActorShell() const {
        return shell_;
    }

    PlayerShell *DefaultPlayerShellPipeline::GetPlayerShell() const {
        return shell_;
    }

    BaseActor *DefaultPlayerShellPipeline::GetActor() const {
        return shell_->GetActor();
    }

    GameWorld *DefaultPlayerShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultPlayerShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }

    void DefaultPlayerShellPipeline::SendPackage(const int flag, const int64_t target, actor::PackageUnique &&pkg) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kSend), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }
}
