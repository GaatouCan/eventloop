#pragma once

#include "AbstractChannel.h"
#include "DefaultChannelHandlerContext.h"
#include "ChannelInboundHandler.h"
#include "ChannelOutboundHandler.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::network {

    using pipeline::DefaultFixedPipeline;

    template<MessageType T>
    class DefaultChannelPipeline : public ChannelPipeline<T>, public DefaultFixedPipeline<DefaultChannelHandlerContext<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        explicit DefaultChannelPipeline(AbstractChannel<T> *channel);
        ~DefaultChannelPipeline() override;

        void FireChannelActive() override;
        void FireChannelInactive() override;

        void FireErrorCode(std::error_code ec) override;
        void FireExceptionCaught(const exception &e) override;

        awaitable<void> FireChannelRead(Wrapper &&msg) override;

        void Disconnect() override;
        [[nodiscard]] bool IsRunning() const override;

        awaitable<void> WriteImmediately(Type *msg) override;
        awaitable<void> WriteImmediately(Wrapper &&msg) override;

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;

    private:
        AbstractChannel<T> * const channel_;
    };

    template<MessageType T>
    DefaultChannelPipeline<T>::DefaultChannelPipeline(AbstractChannel<T> *channel)
        : channel_(channel) {
    }

    template<MessageType T>
    DefaultChannelPipeline<T>::~DefaultChannelPipeline() = default;

    template<MessageType T>
    void DefaultChannelPipeline<T>::FireChannelActive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                handler->ChannelActive(ctx);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::FireChannelInactive() {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                handler->ChannelInactive(ctx);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                handler->HandleErrorCode(ctx, ec);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                handler->CaughtException(ctx, e);
            }
        }
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::FireChannelRead(Wrapper &&msg) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kRead), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                co_await handler->ChannelRead(ctx, (msg == nullptr) ? nullptr : std::move(msg));
            }
        }

        co_return;
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::Disconnect() {
        channel_->Disconnect();
    }

    template<MessageType T>
    bool DefaultChannelPipeline<T>::IsRunning() const {
        return channel_->IsRunning();
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::WriteImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->WriteImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::WriteImmediately(Wrapper &&msg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ChannelHandlerMask::kWrite), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelOutboundHandler<T> *>(ctx->GetHandler())) {
                co_await handler->Write(ctx, std::move(msg));
            }
        }
    }

    template<MessageType T>
    AbstractChannel<T> *DefaultChannelPipeline<T>::GetChannel() const {
        return channel_;
    }
}
