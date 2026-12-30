#include "actor/service/DefaultServiceShellHandlerContext.h"
#include "actor/ActorErrorCode.h"
#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::service {

    using std::exception_ptr;
    using std::error_code;

    DefaultServiceShellHandlerContext::DefaultServiceShellHandlerContext(
        AbstractPipeline<ActorShellHandler> *pipeline,
        const size_t index,
        string name,
        ActorShellHandler *handle,
        HandlerDeleter del
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle, std::move(del)) {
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

    void DefaultServiceShellHandlerContext::fireServiceInitial(DataAsset *data) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kInitial));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireServiceInitial(data);
            return;
        }

        handler->serviceInitial(ctx, data);
    }

    void DefaultServiceShellHandlerContext::fireShellActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireShellActive();
            return;
        }

        handler->actorShellActive(ctx);
    }

    void DefaultServiceShellHandlerContext::fireShellInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireShellInactive();
            return;
        }

        handler->actorShellInactive(ctx);
    }

    void DefaultServiceShellHandlerContext::fireEnvelope(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        handler->handleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellHandlerContext::fireDispose(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kDispose));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireDispose(std::move(evl));
            return;
        }

        handler->handleDispose(ctx, std::move(evl));
    }

    void DefaultServiceShellHandlerContext::fireBeginProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kBeginProcess));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireBeginProcess();
            return;
        }

        handler->handleBeginProcess(ctx);
    }

    void DefaultServiceShellHandlerContext::fireAfterProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kAfterProcess));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireAfterProcess();
            return;
        }

        handler->handleAfterProcess(ctx);
    }

    void DefaultServiceShellHandlerContext::fireErrorCode(const error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireErrorCode(ec);
            return;
        }

        handler->handleErrorCode(ctx, ec);
    }

    void DefaultServiceShellHandlerContext::fireException(exception_ptr ex) noexcept {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", getServiceShell()->getServiceID());
            ctx->fireException(ex);
            return;
        }

        handler->caughtException(ctx, ex);
    }

    AbstractActorShell *DefaultServiceShellHandlerContext::shell() const {
        if (const auto *p = dynamic_cast<DefaultServiceShellPipeline *>(pipeline())) {
            return p->shell();
        }
        return nullptr;
    }

    ServiceShell *DefaultServiceShellHandlerContext::getServiceShell() const {
        if (const auto *p = dynamic_cast<DefaultServiceShellPipeline *>(pipeline())) {
            return p->getServiceShell();
        }
        return nullptr;
    }

    BaseService * DefaultServiceShellHandlerContext::getService() const {
        if (const auto *p = dynamic_cast<DefaultServiceShellPipeline *>(pipeline())) {
            return p->getService();
        }
        return nullptr;
    }

    GameWorld *DefaultServiceShellHandlerContext::getWorld() const {
        if (const auto *p = dynamic_cast<DefaultServiceShellPipeline *>(pipeline())) {
            return p->getWorld();
        }
        return nullptr;
    }

    ServerModule *DefaultServiceShellHandlerContext::getModule(const string &name) const {
        if (const auto *p = dynamic_cast<DefaultServiceShellPipeline *>(pipeline())) {
            return p->getModule(name);
        }
        return nullptr;
    }

    void DefaultServiceShellHandlerContext::sendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage));
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", getServiceShell()->getServiceID());
            ctx->sendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->sendPackage(ctx, flag, target, std::move(pkg));
    }

    error_code DefaultServiceShellHandlerContext::sendRequest(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return ActorErrorCode::kHandlerContextCastFailed;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", getServiceShell()->getServiceID());
            return ctx->sendRequest(flag, target, sess, std::move(pkg));
        }

        return handler->sendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellHandlerContext::sendResponse(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", getServiceShell()->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", getServiceShell()->getServiceID());
            ctx->sendResponse(flag, target, sess, std::move(pkg));
            return;
        }

        handler->sendResponse(ctx, flag, target, sess, std::move(pkg));
    }
};
