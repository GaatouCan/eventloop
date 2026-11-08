#include "actor/service/DefaultServiceShellHandlerContext.h"
#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor {
    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(
        AbstractPipeline<ActorShellHandler> *pipeline,
        const size_t index,
        string name,
        ActorShellHandler *handle
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultServiceShellHandlerContext::~DefaultServiceShellHandlerContext() = default;

    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(DefaultServiceShellHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext(std::move(rhs)) {
    }

    DefaultServiceShellHandlerContext &DefaultServiceShellHandlerContext::operator=(DefaultServiceShellHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext::operator=(std::move(rhs));
        }
        return *this;
    }

    void DefaultServiceShellHandlerContext::FireShellInitial(const DataAsset *data) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kInitial));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireShellInitial(data);
            return;
        }

        handler->OnServiceInitial(ctx, data);
    }

    void DefaultServiceShellHandlerContext::FireShellActive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireShellActive();
            return;
        }

        handler->OnShellActive(ctx);
    }

    void DefaultServiceShellHandlerContext::FireShellInactive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireShellInactive();
            return;
        }

        handler->OnShellInactive(ctx);
    }

    void DefaultServiceShellHandlerContext::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireEnvelope(std::move(evl));
            return;
        }

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellHandlerContext::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireErrorCode(ec);
            return;
        }

        handler->OnHandleErrorCode(ctx, ec);
    }

    void DefaultServiceShellHandlerContext::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ActorShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", GetServiceShell()->GetServiceID());
            ctx->FireExceptionCaught(e);
            return;
        }

        handler->OnExceptionCaught(ctx, e);
    }

    AbstractActorShell *DefaultServiceShellHandlerContext::GetActorShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetActorShell();
        }
        return nullptr;
    }

    ServiceShell *DefaultServiceShellHandlerContext::GetServiceShell() const {
        if (const auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetServiceShell();
        }
        return nullptr;
    }

    BaseService * DefaultServiceShellHandlerContext::GetService() const {
        if (const auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetService();
        }
        return nullptr;
    }

    GameWorld *DefaultServiceShellHandlerContext::GetWorld() const {
        if (const auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetWorld();
        }
        return nullptr;
    }

    ServerModule *DefaultServiceShellHandlerContext::GetModule(const string &name) const {
        if (const auto *pipeline = dynamic_cast<DefaultServiceShellPipeline *>(this->GetPipeline())) {
            return pipeline->GetModule(name);
        }
        return nullptr;
    }

    void DefaultServiceShellHandlerContext::SendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", GetServiceShell()->GetServiceID());
            ctx->SendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::SendRequest(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", GetServiceShell()->GetServiceID());
            ctx->SendRequest(flag, target, sess, std::move(pkg));
            return;
        }

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::SendResponse(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", GetServiceShell()->GetServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", GetServiceShell()->GetServiceID());
            ctx->SendResponse(flag, target, sess, tick, std::move(pkg));
            return;
        }

        handler->SendResponse(ctx, flag, target, sess, tick, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::PushRunnable(Runnable &&func) {
        GetServiceShell()->PushRunnable(std::move(func));
    }
};
