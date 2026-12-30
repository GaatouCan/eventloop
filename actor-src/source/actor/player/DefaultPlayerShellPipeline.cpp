#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/ActorErrorCode.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::player {

    using std::exception_ptr;
    using std::error_code;

    DefaultPlayerShellPipeline::DefaultPlayerShellPipeline(PlayerShell *shell)
        : shell_(shell) {

    }

    DefaultPlayerShellPipeline::~DefaultPlayerShellPipeline() = default;

    void DefaultPlayerShellPipeline::firePlayerInitial(
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        auto *raw = this->findNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->firePlayerInitial(ch, data);
            return;
        }

        handler->playerInitial(ctx, ch, data);
    }

    void DefaultPlayerShellPipeline::fireShellActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireShellActive();
            return;
        }

        handler->actorShellActive(ctx);
    }

    void DefaultPlayerShellPipeline::fireShellInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireShellInactive();
            return;
        }

        handler->actorShellInactive(ctx);
    }

    void DefaultPlayerShellPipeline::fireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->findNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kRebind), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireChannelRebind(ch);
            return;
        }

        handler->channelRebind(ctx, ch);
    }

    void DefaultPlayerShellPipeline::fireEnvelope(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        handler->handleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellPipeline::fireDispose(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kDispose), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireDispose(std::move(evl));
            return;
        }

        handler->handleDispose(ctx, std::move(evl));
    }

    void DefaultPlayerShellPipeline::fireBeginProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kBeginProcess), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireBeginProcess();
            return;
        }

        handler->handleBeginProcess(ctx);
    }

    void DefaultPlayerShellPipeline::fireAfterProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kAfterProcess), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireAfterProcess();
            return;
        }

        handler->handleAfterProcess(ctx);
    }

    void DefaultPlayerShellPipeline::fireErrorCode(const error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireErrorCode(ec);
            return;
        }

        handler->handleErrorCode(ctx, ec);
    }

    void DefaultPlayerShellPipeline::fireException(exception_ptr ex) noexcept {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", shell_->getPlayerID());
            ctx->fireException(ex);
            return;
        }

        handler->caughtException(ctx, ex);
    }

    AbstractActorShell *DefaultPlayerShellPipeline::shell() const {
        return shell_;
    }

    PlayerShell *DefaultPlayerShellPipeline::getPlayerShell() const {
        return shell_;
    }

    BasePlayer *DefaultPlayerShellPipeline::getPlayer() const {
        return shell_->getPlayer();
    }

    GameWorld *DefaultPlayerShellPipeline::getWorld() const {
        return shell_->getWorld();
    }

    ServerModule *DefaultPlayerShellPipeline::getModule(const string &name) const {
        return shell_->getModule(name);
    }

    void DefaultPlayerShellPipeline::sendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->getPlayerID());
            ctx->sendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->sendPackage(ctx, flag, target, std::move(pkg));
    }

    error_code DefaultPlayerShellPipeline::sendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendRequest), nullptr);
        if (raw == nullptr)
            return ActorErrorCode::kHandlerContextNotFound;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return ActorErrorCode::kHandlerContextCastFailed;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->getPlayerID());
            return ctx->sendRequest(flag, target, sess, std::move(pkg));
        }

        return handler->sendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::sendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendResponse), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", shell_->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", shell_->getPlayerID());
            ctx->sendResponse(flag, target, sess, std::move(pkg));
            return;
        }

        handler->sendResponse(ctx, flag, target, sess, std::move(pkg));
    }
}
