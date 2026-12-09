#pragma once

#include "network/ChannelHandlerContext.h"
#include "network/AbstractChannel.h"
#include "network/ChannelInboundHandler.h"
#include "network/ChannelOutboundHandler.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::network {

    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;
    using std::string;
    using std::error_code;
    using std::exception_ptr;

    template<MessageType T>
    class DefaultChannelHandlerContext : public ChannelHandlerContext<T>, public DefaultFixedHandlerContext<ChannelHandler<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;
        using HandlerDeleter = DefaultFixedHandlerContext<ChannelHandler<T>>::HandlerDeleter;

        DefaultChannelHandlerContext(AbstractPipeline<ChannelHandler<T>> *pipeline, size_t index, string name, ChannelHandler<T> *handle, HandlerDeleter del);
        ~DefaultChannelHandlerContext() override;

        DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept;
        DefaultChannelHandlerContext &operator=(DefaultChannelHandlerContext &&rhs) noexcept;

        [[nodiscard]] AbstractChannel<T> *channel() const override;
        [[nodiscard]] TcpSocket *socket() const override;

        void fireChannelActive() override;
        void fireChannelInactive() override;

        void fireErrorCode(error_code ec) override;
        void fireException(exception_ptr ex) noexcept override;

        awaitable<void> fireChannelRead(Wrapper &&msg) override;

        void disconnect() override;
        [[nodiscard]] bool isRunning() const override;

        awaitable<void> writeImmediately(Type *msg) override;
        awaitable<void> writeImmediately(Wrapper &&msg) override;
    };

    template<MessageType T>
    DefaultChannelHandlerContext<T>::DefaultChannelHandlerContext(
        AbstractPipeline<ChannelHandler<T>> *pipeline,
        size_t index,
        string name,
        ChannelHandler<T> *handle,
        HandlerDeleter del
    ) : DefaultFixedHandlerContext<ChannelHandler<T>>(pipeline, index, std::move(name), handle, std::move(del)) {

    }

    template<MessageType T>
    DefaultChannelHandlerContext<T>::~DefaultChannelHandlerContext() = default;

    template<MessageType T>
    DefaultChannelHandlerContext<T>::DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext<ChannelHandler<T> >(std::move(rhs)) {
    }

    template<MessageType T>
    DefaultChannelHandlerContext<T> &DefaultChannelHandlerContext<T>::operator=(
        DefaultChannelHandlerContext &&rhs
    ) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext<ChannelHandler<T> >::operator=(std::move(rhs));
        }
        return *this;
    }

    template<MessageType T>
    AbstractChannel<T> *DefaultChannelHandlerContext<T>::channel() const {
        if (auto *pipeline = dynamic_cast<ChannelPipeline<T> *>(this->pipeline())) {
            return pipeline->channel();
        }
        return nullptr;
    }

    template<MessageType T>
    TcpSocket *DefaultChannelHandlerContext<T>::socket() const {
        return this->channel()->socket();
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::fireChannelActive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kActive));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->handler())) {
                handler->channelActive(next);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::fireChannelInactive() {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->handler())) {
                handler->channelInactive(next);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::fireErrorCode(error_code ec) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->handler())) {
                handler->handleErrorCode(next, ec);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::fireException(exception_ptr ex) noexcept {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kException));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->handler())) {
                handler->caughtException(next, std::move(ex));
            }
        }
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::fireChannelRead(Wrapper &&msg) {
        auto *raw = this->findNextInboundContext(static_cast<int>(ChannelHandlerMask::kRead));
        if (raw == nullptr)
            co_return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->handler())) {
                co_await handler->channelRead(next, std::move(msg));
            }
        }
        co_return;
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::disconnect() {
        auto *ch = this->channel();
        if (ch != nullptr) {
            return ch->disconnect();
        }
    }

    template<MessageType T>
    bool DefaultChannelHandlerContext<T>::isRunning() const {
        const auto *ch = this->channel();
        if (ch != nullptr) {
            return ch->isRunning();
        }
        return false;
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::writeImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->writeImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::writeImmediately(Wrapper &&msg) {
        auto *raw = this->findPreviousOutboundContext(static_cast<int>(ChannelHandlerMask::kWrite));
        if (raw == nullptr)
            co_return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelOutboundHandler<T> *>(next->handler())) {
                co_await handler->write(next, std::move(msg));
            }
        }
    }
}
