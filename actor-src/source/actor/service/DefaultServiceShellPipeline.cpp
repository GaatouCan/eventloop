#include "actor/service/DefaultServiceShellPipeline.h"
#include "actor/ActorErrorCode.h"
#include "actor/service/ServiceShell.h"
#include "actor/service/ServiceShellInboundHandler.h"
#include "actor/service/ServiceShellOutboundHandler.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::service {

    using std::exception_ptr;
    using std::error_code;

    DefaultServiceShellPipeline::DefaultServiceShellPipeline(ServiceShell *shell)
        : shell_(shell) {
    }

    DefaultServiceShellPipeline::~DefaultServiceShellPipeline() = default;

    void DefaultServiceShellPipeline::fireServiceInitial(DataAsset *data) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ServiceShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultServiceShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ServiceShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireServiceInitial(data);
            return;
        }

        handler->serviceInitial(ctx, data);
    }

    void DefaultServiceShellPipeline::fireShellActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireShellActive();
            return;
        }

        handler->actorShellActive(ctx);
    }

    void DefaultServiceShellPipeline::fireShellInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireShellInactive();
            return;
        }

        handler->actorShellInactive(ctx);
    }

    void DefaultServiceShellPipeline::fireEnvelope(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireEnvelope(std::move(evl));
            return;
        }

        handler->handleEnvelope(ctx, std::move(evl));
    }

    void DefaultServiceShellPipeline::fireDispose(Envelope &&evl) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kDispose), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireDispose(std::move(evl));
            return;
        }

        handler->handleDispose(ctx, std::move(evl));
    }

    void DefaultServiceShellPipeline::fireBeginProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kBeginProcess), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireBeginProcess();
            return;
        }

        handler->handleBeginProcess(ctx);
    }

    void DefaultServiceShellPipeline::fireAfterProcess() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kAfterProcess), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireAfterProcess();
            return;
        }

        handler->handleAfterProcess(ctx);
    }

    void DefaultServiceShellPipeline::fireErrorCode(const error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireErrorCode(ec);
            return;
        }

        handler->handleErrorCode(ctx, ec);
    }

    void DefaultServiceShellPipeline::fireException(const exception_ptr ex) noexcept {
        auto *raw = this->findNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast inbound handler failed", shell_->getServiceID());
            ctx->fireException(ex);
            return;
        }

        handler->caughtException(ctx, ex);
    }

    void DefaultServiceShellPipeline::sendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr) {
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->getServiceID());
            ctx->sendPackage(flag, target, std::move(pkg));
            return;
        }

        handler->sendPackage(ctx, flag, target, std::move(pkg));
    }

    error_code DefaultServiceShellPipeline::sendRequest(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return ActorErrorCode::kHandlerContextCastFailed;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->getServiceID());
            return ctx->sendRequest(flag, target, sess, std::move(pkg));
        }

        return handler->sendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultServiceShellPipeline::sendResponse(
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
            SPDLOG_ERROR("Service[{}] Cast pipeline context failed", shell_->getServiceID());
            return;
        }

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->handler());
        if (handler == nullptr) {
            SPDLOG_WARN("Service[{}] Cast outbound handler failed", shell_->getServiceID());
            ctx->sendResponse(flag, target, sess, std::move(pkg));
            return;
        }

        handler->sendResponse(ctx, flag, target, sess, std::move(pkg));
    }

    ServiceShell *DefaultServiceShellPipeline::getServiceShell() const {
        return shell_;
    }

    AbstractActorShell *DefaultServiceShellPipeline::shell() const {
        return shell_;
    }

    BaseService *DefaultServiceShellPipeline::getService() const {
        return shell_->getService();
    }

    GameWorld *DefaultServiceShellPipeline::getWorld() const {
        return shell_->getWorld();
    }

    ServerModule *DefaultServiceShellPipeline::getModule(const string &name) const {
        return shell_->getModule(name);
    }
};
