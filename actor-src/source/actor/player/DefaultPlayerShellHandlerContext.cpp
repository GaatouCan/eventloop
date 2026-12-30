#include "actor/player/DefaultPlayerShellHandlerContext.h"
#include "actor/ActorErrorCode.h"
#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::player{

    using std::exception_ptr;
    using std::error_code;

    DefaultPlayerShellHandlerContext::DefaultPlayerShellHandlerContext(
        AbstractPipeline<ActorShellHandler> *pipeline,
        const size_t index,
        string name,
        ActorShellHandler *handle,
        HandlerDeleter del
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle, std::move(del)) {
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

    void DefaultPlayerShellHandlerContext::firePlayerInitial(
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        auto *raw = this->findNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInitial));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->firePlayerInitial(ch, data);
            return;
        }

        handler->playerInitial(ctx, ch, data);
    }

    void DefaultPlayerShellHandlerContext::fireShellActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireShellActive();
            return;
        }

        handler->actorShellActive(ctx);
    }

    void DefaultPlayerShellHandlerContext::fireShellInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireShellInactive();
            return;
        }

        handler->actorShellInactive(ctx);
    }

    void DefaultPlayerShellHandlerContext::fireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->findNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kRebind));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireChannelRebind(ch);
            return;
        }

        handler->channelRebind(ctx, ch);
    }

    void DefaultPlayerShellHandlerContext::fireEnvelope(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        handler->handleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellHandlerContext::fireDispose(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kDispose));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireDispose(std::move(evl));
            return;
        }

        handler->handleDispose(ctx, std::move(evl));
    }

    void DefaultPlayerShellHandlerContext::fireBeginProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kBeginProcess));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireBeginProcess();
            return;
        }

        handler->handleBeginProcess(ctx);
    }

    void DefaultPlayerShellHandlerContext::fireAfterProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kAfterProcess));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireAfterProcess();
            return;
        }

        handler->handleAfterProcess(ctx);
    }

    void DefaultPlayerShellHandlerContext::fireErrorCode(const error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireErrorCode(ec);
            return;
        }

        handler->handleErrorCode(ctx, ec);
    }

    void DefaultPlayerShellHandlerContext::fireException(exception_ptr ex) noexcept {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", getPlayerShell()->getPlayerID());
            ctx->fireException(ex);
            return;
        }

        handler->caughtException(ctx, ex);
    }

    void DefaultPlayerShellHandlerContext::sendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", getPlayerShell()->getPlayerID());
            ctx->sendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->sendPackage(ctx, flag, target, std::move(pkg));
    }

    error_code DefaultPlayerShellHandlerContext::sendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendRequest));
        if (raw == nullptr)
            return ActorErrorCode::kHandlerContextNotFound;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return ActorErrorCode::kHandlerContextCastFailed;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", getPlayerShell()->getPlayerID());
            return ctx->sendRequest(flag, target, sess, std::move(pkg));
        }

        return handler->sendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellHandlerContext::sendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendResponse));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", getPlayerShell()->getPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", getPlayerShell()->getPlayerID());
            ctx->sendResponse(flag, target, sess, std::move(pkg));
            return;
        }

        handler->sendResponse(ctx, flag, target, sess, std::move(pkg));
    }

    AbstractActorShell *DefaultPlayerShellHandlerContext::shell() const {
        if (const auto *p = dynamic_cast<DefaultPlayerShellPipeline *>(pipeline())) {
            return p->shell();
        }
        return nullptr;
    }

    PlayerShell *DefaultPlayerShellHandlerContext::getPlayerShell() const {
        if (const auto *p = dynamic_cast<DefaultPlayerShellPipeline *>(pipeline())) {
            return p->getPlayerShell();
        }
        return nullptr;
    }

    BasePlayer *DefaultPlayerShellHandlerContext::getPlayer() const {
        if (const auto *p = dynamic_cast<DefaultPlayerShellPipeline *>(pipeline())) {
            return p->getPlayer();
        }
        return nullptr;
    }

    GameWorld *DefaultPlayerShellHandlerContext::getWorld() const {
        if (const auto *p = dynamic_cast<DefaultPlayerShellPipeline *>(pipeline())) {
            return p->getWorld();
        }
        return nullptr;
    }

    ServerModule *DefaultPlayerShellHandlerContext::getModule(const string &name) const {
        if (const auto *p = dynamic_cast<DefaultPlayerShellPipeline *>(pipeline())) {
            return p->getModule(name);
        }
        return nullptr;
    }
}
