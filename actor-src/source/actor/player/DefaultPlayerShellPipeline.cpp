#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

namespace uranus::actor {
    DefaultPlayerShellPipeline::DefaultPlayerShellPipeline(PlayerShell *shell)
        : shell_(shell) {

    }

    DefaultPlayerShellPipeline::~DefaultPlayerShellPipeline() = default;

    void DefaultPlayerShellPipeline::FirePlayerInitial(const shared_ptr<PlayerChannel> &ch, DataAsset *data) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnPlayerInitial(ctx, ch, data);
    }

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

    AbstractActorShell<BasePlayer, PlayerShellHandler> *DefaultPlayerShellPipeline::GetActorShell() const {
        return shell_;
    }

    PlayerShell *DefaultPlayerShellPipeline::GetPlayerShell() const {
        return shell_;
    }

    BasePlayer *DefaultPlayerShellPipeline::GetPlayer() const {
        return shell_->GetActor();
    }

    GameWorld *DefaultPlayerShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultPlayerShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }

    void DefaultPlayerShellPipeline::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(PlayerShellHandlerMask::kSendPackage), nullptr);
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

    void DefaultPlayerShellPipeline::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(PlayerShellHandlerMask::kSendRequest), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(PlayerShellHandlerMask::kSendResponse), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendResponse(ctx, flag, target, sess, std::move(pkg));
    }
}
