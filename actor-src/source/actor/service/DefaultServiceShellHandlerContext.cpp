#include "actor/service/DefaultServiceShellHandlerContext.h"
#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor {
    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(
        AbstractPipeline<ServiceShellHandler> *pipeline,
        const size_t index,
        string name,
        ServiceShellHandler *handle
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

    void DefaultServiceShellHandlerContext::FireShellInitial(DataAsset *data) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kInitial));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnServiceInitial(ctx, data);
    }

    void DefaultServiceShellHandlerContext::FireShellActive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(ctx);
    }

    void DefaultServiceShellHandlerContext::FireShellInactive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(ctx);
    }

    void DefaultServiceShellHandlerContext::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellHandlerContext::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ServiceShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(ctx, e);
    }

    AbstractActorShell<BaseService, ServiceShellHandler> *DefaultServiceShellHandlerContext::GetActorShell() const {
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

    void DefaultServiceShellHandlerContext::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendPackage));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendRequest));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendResponse));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendResponse(ctx, flag, target, sess, std::move(pkg));
    }
};
