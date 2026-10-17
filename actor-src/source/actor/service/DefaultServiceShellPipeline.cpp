#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor {
    DefaultServiceShellPipeline::DefaultServiceShellPipeline(ServiceShell *shell)
        : shell_(shell) {
    }

    DefaultServiceShellPipeline::~DefaultServiceShellPipeline() = default;

    void DefaultServiceShellPipeline::FireShellInitial(DataAsset *data) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnServiceInitial(ctx, data);
    }

    void DefaultServiceShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(ctx);
    }

    void DefaultServiceShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(ctx);
    }

    void DefaultServiceShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(ctx, e);
    }

    void DefaultServiceShellPipeline::SendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSend), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    ServiceShell *DefaultServiceShellPipeline::GetServiceShell() const {
        return shell_;
    }

    AbstractActorShell<BaseService, ServiceShellHandler> *DefaultServiceShellPipeline::GetActorShell() const {
        return shell_;
    }

    BaseService *DefaultServiceShellPipeline::GetService() const {
        return shell_->GetActor();
    }

    GameWorld *DefaultServiceShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultServiceShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }

    int32_t DefaultServiceShellPipeline::CreateTimer(ServiceTimerCallback &&cb, const int64_t tick, const int32_t rate) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kCreateTimer), nullptr);
        if (raw == nullptr)
            return -1;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return -1;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return -1;

        return handler->CreateTimer(ctx, std::move(cb), tick, rate);
    }

    void DefaultServiceShellPipeline::CancelTimer(const int32_t tid) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kCancelTimer), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->CancelTimer(ctx, tid);
    }
};
