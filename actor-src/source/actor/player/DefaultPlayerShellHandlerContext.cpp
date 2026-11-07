#include "actor/player/DefaultPlayerShellHandlerContext.h"
#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {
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

    void DefaultPlayerShellHandlerContext::FirePlayerInitial(
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(PlayerShellHandlerMask::kInitial));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FirePlayerInitial(ch, data);
            return;
        }

        handler->OnPlayerInitial(ctx, ch, data);
    }

    void DefaultPlayerShellHandlerContext::FireShellActive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireShellActive();
            return;
        }

        handler->OnShellActive(ctx);
    }

    void DefaultPlayerShellHandlerContext::FireShellInactive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireShellInactive();
            return;
        }

        handler->OnShellInactive(ctx);
    }

    void DefaultPlayerShellHandlerContext::FireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(PlayerShellHandlerMask::kRebind));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireChannelRebind(ch);
            return;
        }

        handler->OnChannelRebind(ctx, ch);
    }

    void DefaultPlayerShellHandlerContext::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellHandlerContext::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireErrorCode(ec);
            return;
        }

        handler->OnHandleErrorCode(ctx, ec);
    }

    void DefaultPlayerShellHandlerContext::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast inbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->FireExceptionCaught(e);
            return;
        }

        handler->OnExceptionCaught(ctx, e);
    }

    void DefaultPlayerShellHandlerContext::SendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->SendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultPlayerShellHandlerContext::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendRequest));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->SendRequest(flag, target, sess, std::move(pkg));
            return;
        }

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellHandlerContext::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        const uint32_t tick,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendResponse));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Player[{}] Cast pipeline context failed", GetPlayerShell()->GetPlayerID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Player[{}] Cast outbound handler failed", GetPlayerShell()->GetPlayerID());
            ctx->SendResponse(flag, target, sess, tick, std::move(pkg));
            return;
        }

        handler->SendResponse(ctx, flag, target, sess, tick, std::move(pkg));
    }

    void DefaultPlayerShellHandlerContext::PushRunnable(Runnable &&func) {
        GetPlayerShell()->PushRunnable(std::move(func));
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

    BasePlayer *DefaultPlayerShellHandlerContext::GetPlayer() const {
        if (const auto *pipeline = dynamic_cast<DefaultPlayerShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetPlayer();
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
