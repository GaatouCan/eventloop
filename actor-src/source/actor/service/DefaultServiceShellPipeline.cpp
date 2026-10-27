#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

namespace uranus::actor {
    DefaultServiceShellPipeline::DefaultServiceShellPipeline(ServiceShell *shell)
        : shell_(shell) {
    }

    DefaultServiceShellPipeline::~DefaultServiceShellPipeline() = default;

    // 插入接口统一在入口校验 handler 类型：Pipeline 按 ActorShellHandler 存储，错类型的 handler 会被 mask 命中后 cast 失败，静默中断事件链
    // handler 的所有权已转交给 pipeline，校验失败时由 pipeline 负责释放
    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::PushFront(ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::PushFront(handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::PushBack(ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::PushBack(handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::PushFront(const string &name, ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::PushFront(name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::PushBack(const string &name, ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::PushBack(name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::InsertBefore(const string &target, ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::InsertBefore(target, handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::InsertAfter(const string &target, ActorShellHandler *handler) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::InsertAfter(target, handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::InsertBefore(
        const string &target,
        const string &name,
        ActorShellHandler *handler
    ) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::InsertBefore(target, name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultServiceShellPipeline::InsertAfter(
        const string &target,
        const string &name,
        ActorShellHandler *handler
    ) {
        if (dynamic_cast<ServiceShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Service shell pipeline handler is not ServiceShellHandler");
        }

        return DefaultFixedPipeline::InsertAfter(target, name, handler);
    }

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
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendPackage), nullptr);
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

    void DefaultServiceShellPipeline::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendRequest), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellPipeline::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ServiceShellHandlerMask::kSendResponse), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ServiceShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ServiceShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendResponse(ctx, flag, target, sess, std::move(pkg));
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
