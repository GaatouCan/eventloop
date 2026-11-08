#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {
    DefaultServiceShellPipeline::DefaultServiceShellPipeline(ServiceShell *shell)
        : shell_(shell) {
    }

    DefaultServiceShellPipeline::~DefaultServiceShellPipeline() = default;

    void DefaultServiceShellPipeline::FireShellInitial(const DataAsset *data) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireShellInitial(data);
            return;
        }

        handler->OnServiceInitial(ctx, data);
    }

    void DefaultServiceShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireShellActive();
            return;
        }

        handler->OnShellActive(ctx);
    }

    void DefaultServiceShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireShellInactive();
            return;
        }

        handler->OnShellInactive(ctx);
    }

    void DefaultServiceShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellPipeline::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireErrorCode(ec);
            return;
        }

        handler->OnHandleErrorCode(ctx, ec);
    }

    void DefaultServiceShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->GetServiceID());
            ctx->FireExceptionCaught(e);
            return;
        }

        handler->OnExceptionCaught(ctx, e);
    }

    void DefaultServiceShellPipeline::SendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->GetServiceID());
            ctx->SendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultServiceShellPipeline::SendRequest(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->GetServiceID());
            ctx->SendRequest(flag, target, sess, std::move(pkg));
            return;
        }

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellPipeline::SendResponse(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->GetServiceID());
            ctx->SendResponse(flag, target, sess, tick, std::move(pkg));
            return;
        }

        handler->SendResponse(ctx, flag, target, sess, tick, std::move(pkg));
    }

    void DefaultServiceShellPipeline::PushRunnable(Runnable &&func) {
        shell_->PushRunnable(std::move(func));
    }

    ServiceShell *DefaultServiceShellPipeline::GetServiceShell() const {
        return shell_;
    }

    AbstractActorShell *DefaultServiceShellPipeline::GetActorShell() const {
        return shell_;
    }

    BaseService *DefaultServiceShellPipeline::GetService() const {
        return shell_->GetService();
    }

    GameWorld *DefaultServiceShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultServiceShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }
};
