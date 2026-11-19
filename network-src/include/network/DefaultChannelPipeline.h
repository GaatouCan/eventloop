#pragma once

#include "network/AbstractChannel.h"
#include "network/ChannelInboundHandler.h"
#include "network/ChannelOutboundHandler.h"
#include "network/DefaultChannelHandlerContext.h"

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

        void fireChannelActive() override;
        void fireChannelInactive() override;

        void fireErrorCode(std::error_code ec) override;
        void fireException(const exception &e) override;

        awaitable<void> fireChannelRead(Wrapper &&msg) override;

        void disconnect() override;
        [[nodiscard]] bool isRunning() const override;

        awaitable<void> writeImmediately(Type *msg) override;
        awaitable<void> writeImmediately(Wrapper &&msg) override;

        [[nodiscard]] AbstractChannel<T> *channel() const override;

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
    void DefaultChannelPipeline<T>::fireChannelActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kActive), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->handler())) {
                handler->channelActive(ctx);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::fireChannelInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kInactive), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->handler())) {
                handler->channelInactive(ctx);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::fireErrorCode(std::error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kErrorCode), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->handler())) {
                handler->handleErrorCode(ctx, ec);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::fireException(const exception &e) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kException), nullptr);
        if (raw == nullptr)
            return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->handler())) {
                handler->caughtException(ctx, e);
            }
        }
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::fireChannelRead(Wrapper &&msg) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kRead), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->handler())) {
                co_await handler->channelRead(ctx, (msg == nullptr) ? nullptr : std::move(msg));
            }
        }

        co_return;
    }

    template<MessageType T>
    void DefaultChannelPipeline<T>::disconnect() {
        channel_->disconnect();
    }

    template<MessageType T>
    bool DefaultChannelPipeline<T>::isRunning() const {
        return channel_->isRunning();
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::writeImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->writeImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> DefaultChannelPipeline<T>::writeImmediately(Wrapper &&msg) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ChannelHandlerMask::kWrite), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelOutboundHandler<T> *>(ctx->handler())) {
                co_await handler->write(ctx, std::move(msg));
            }
        }
    }

    template<MessageType T>
    AbstractChannel<T> *DefaultChannelPipeline<T>::channel() const {
        return channel_;
    }
}
