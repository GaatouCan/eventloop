#include "actor/player/DefaultPlayerShellPipeline.h"
#include "actor/player/PlayerShell.h"
#include "actor/player/PlayerShellInboundHandler.h"
#include "actor/player/PlayerShellOutboundHandler.h"

namespace uranus::actor {
    DefaultPlayerShellPipeline::DefaultPlayerShellPipeline(PlayerShell *shell)
        : shell_(shell) {

    }

    DefaultPlayerShellPipeline::~DefaultPlayerShellPipeline() = default;

    // 插入接口统一在入口校验 handler 类型：Pipeline 按 ActorShellHandler 存储，错类型的 handler 会被 mask 命中后 cast 失败，静默中断事件链
    // handler 的所有权已转交给 pipeline，校验失败时由 pipeline 负责释放
    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::PushFront(ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::PushFront(handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::PushBack(ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::PushBack(handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::PushFront(const string &name, ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::PushFront(name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::PushBack(const string &name, ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::PushBack(name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::InsertBefore(const string &target, ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::InsertBefore(target, handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::InsertAfter(const string &target, ActorShellHandler *handler) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::InsertAfter(target, handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::InsertBefore(
        const string &target,
        const string &name,
        ActorShellHandler *handler
    ) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::InsertBefore(target, name, handler);
    }

    Pipeline<ActorShellHandler> &DefaultPlayerShellPipeline::InsertAfter(
        const string &target,
        const string &name,
        ActorShellHandler *handler
    ) {
        if (dynamic_cast<PlayerShellHandler *>(handler) == nullptr) {
            delete handler;
            throw std::invalid_argument("Player shell pipeline handler is not PlayerShellHandler");
        }

        return DefaultFixedPipeline::InsertAfter(target, name, handler);
    }

    void DefaultPlayerShellPipeline::FirePlayerInitial(
        const shared_ptr<PlayerChannel> &ch,
        DataAsset *data
    ) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kInitial), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<PlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnPlayerInitial(ctx, ch, data);
    }

    void DefaultPlayerShellPipeline::FireShellActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellActive(ctx);
    }

    void DefaultPlayerShellPipeline::FireShellInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnShellInactive(ctx);
    }

    void DefaultPlayerShellPipeline::FireChannelRebind(const shared_ptr<PlayerChannel> &ch) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(PlayerShellHandlerMask::kRebind), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<DefaultPlayerShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<PlayerShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnChannelRebind(ctx, ch);
    }

    void DefaultPlayerShellPipeline::FireEnvelope(Envelope &&evl) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kReceived), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnHandleEnvelope(ctx, std::move(evl));
    }

    void DefaultPlayerShellPipeline::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ActorShellHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellInboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->OnExceptionCaught(ctx, e);
    }

    AbstractActorShell *DefaultPlayerShellPipeline::GetActorShell() const {
        return shell_;
    }

    PlayerShell *DefaultPlayerShellPipeline::GetPlayerShell() const {
        return shell_;
    }

    BasePlayer *DefaultPlayerShellPipeline::GetPlayer() const {
        return shell_->GetPlayer();
    }

    GameWorld *DefaultPlayerShellPipeline::GetWorld() const {
        return shell_->GetWorld();
    }

    ServerModule *DefaultPlayerShellPipeline::GetModule(const string &name) const {
        return shell_->GetModule(name);
    }

    void DefaultPlayerShellPipeline::SendPackage(
        const int flag,
        const int64_t target,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendPackage), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendPackage(ctx, flag, target, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::SendRequest(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendRequest), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendRequest(ctx, flag, target, sess, std::move(pkg));
    }

    void DefaultPlayerShellPipeline::SendResponse(
        const int flag,
        const int64_t target,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ActorShellHandlerMask::kSendResponse), nullptr);
        if (raw == nullptr)
            return;

        auto *ctx = dynamic_cast<ActorShellHandlerContext *>(raw);
        if (ctx == nullptr)
            return;

        auto *handler = dynamic_cast<ActorShellOutboundHandler *>(ctx->GetHandler());
        if (handler == nullptr)
            return;

        handler->SendResponse(ctx, flag, target, sess, std::move(pkg));
    }
}
