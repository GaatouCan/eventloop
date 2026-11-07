#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {
    DefaultPlayerShellPipeline::DefaultPlayerShellPipeline(PlayerShell *shell)
        : shell_(shell) {

    }

    DefaultPlayerShellPipeline::~DefaultPlayerShellPipeline() = default;

    void DefaultPlayerShellPipeline::FirePlayerInitial(
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FirePlayerInitial(ch, data);
            return;
        }

        handler->OnPlayerInitial(ctx, ch, data);
    }

    void DefaultPlayerShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireShellActive();
            return;
        }

        handler->OnShellActive(ctx);
    }

    void DefaultPlayerShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireShellInactive();
            return;
        }

        handler->OnShellInactive(ctx);
    }

    void DefaultPlayerShellPipeline::FireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kRebind), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireChannelRebind(ch);
            return;
        }

        handler->OnChannelRebind(ctx, ch);
    }

    void DefaultPlayerShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellPipeline::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireErrorCode(ec);
            return;
        }

        handler->OnHandleErrorCode(ctx, ec);
    }

    void DefaultPlayerShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->GetPlayerID());
            ctx->FireExceptionCaught(e);
            return;
        }

        handler->OnExceptionCaught(ctx, e);
    }

    AbstractActorShell *DefaultPlayerShellPipeline::GetActorShell() const {
        return shell_;
    }

    PlayerShell *DefaultPlayerShellPipeline::GetPlayerShell() const {
        return shell_;
    }

    BasePlayer *DefaultPlayerShellPipeline::GetPlayer() const {
        return shell_->GetPlayer();
    }

    GameWorld *DefaultPlayerShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultPlayerShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }

    void DefaultPlayerShellPipeline::SendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->GetPlayerID());
            ctx->SendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendRequest), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->GetPlayerID());
            ctx->SendRequest(flag, target, sess, std::move(pkg));
            return;
        }

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        const uint32_t tick,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendResponse), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->GetPlayerID());
            ctx->SendResponse(flag, target, sess, tick, std::move(pkg));
            return;
        }

        handler->SendResponse(ctx, flag, target, sess, tick, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::PushRunnable(Runnable &&func) {
        shell_->PushRunnable(std::move(func));
    }
}
