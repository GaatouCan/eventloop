#pragma once

#include "ChannelHandlerContext.h"
#include "AbstractChannel.h"
#include "ChannelInboundHandler.h"
#include "ChannelOutboundHandler.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::network {

    using pipeline::DefaultFixedHandlerContext;
    using pipeline::AbstractPipeline;
    using std::string;

    template<MessageType T>
    class DefaultChannelHandlerContext : public ChannelHandlerContext<T>, public DefaultFixedHandlerContext<ChannelHandler<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        DefaultChannelHandlerContext(AbstractPipeline<ChannelHandler<T>> *pipeline, size_t index, string name, ChannelHandler<T> *handle);
        ~DefaultChannelHandlerContext() override;

        DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept;
        DefaultChannelHandlerContext &operator=(DefaultChannelHandlerContext &&rhs) noexcept;

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;
        [[nodiscard]] TcpSocket *GetSocket() const override;

        void FireChannelActive() override;
        void FireChannelInactive() override;

        void FireErrorCode(std::error_code ec) override;
        void FireExceptionCaught(const exception &e) override;

        awaitable<void> FireChannelRead(Wrapper &&msg) override;

        void Disconnect() override;
        [[nodiscard]] bool IsRunning() const override;

        awaitable<void> WriteImmediately(Type *msg) override;
        awaitable<void> WriteImmediately(Wrapper &&msg) override;
    };

    template<MessageType T>
    DefaultChannelHandlerContext<T>::DefaultChannelHandlerContext(
        AbstractPipeline<ChannelHandler<T>> *pipeline,
        size_t index,
        string name,
        ChannelHandler<T> *handle
    ) : DefaultFixedHandlerContext<ChannelHandler<T>>(pipeline, index, std::move(name), handle) {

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
    AbstractChannel<T> *DefaultChannelHandlerContext<T>::GetChannel() const {
        if (auto *pipeline = dynamic_cast<ChannelPipeline<T> *>(this->GetPipeline())) {
            return pipeline->GetChannel();
        }
        return nullptr;
    }

    template<MessageType T>
    TcpSocket *DefaultChannelHandlerContext<T>::GetSocket() const {
        return this->GetChannel()->GetSocket();
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::FireChannelActive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ChannelHandlerMask::kActive));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->GetHandler())) {
                handler->ChannelActive(next);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::FireChannelInactive() {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ChannelHandlerMask::kInactive));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->GetHandler())) {
                handler->ChannelInactive(next);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::FireErrorCode(std::error_code ec) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ChannelHandlerMask::kErrorCode));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->GetHandler())) {
                handler->HandleErrorCode(next, ec);
            }
        }
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::FireExceptionCaught(const exception &e) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ChannelHandlerMask::kException));
        if (raw == nullptr)
            return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->GetHandler())) {
                handler->CaughtException(next, e);
            }
        }
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::FireChannelRead(Wrapper &&msg) {
        auto *raw = this->FindNextPipelineContext(static_cast<int>(ChannelHandlerMask::kRead));
        if (raw == nullptr)
            co_return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(next->GetHandler())) {
                co_await handler->ChannelRead(next, std::move(msg));
            }
        }
        co_return;
    }

    template<MessageType T>
    void DefaultChannelHandlerContext<T>::Disconnect() {
        auto *ch = this->GetChannel();
        if (ch != nullptr) {
            return ch->Disconnect();
        }
    }

    template<MessageType T>
    bool DefaultChannelHandlerContext<T>::IsRunning() const {
        const auto *ch = this->GetChannel();
        if (ch != nullptr) {
            return ch->IsRunning();
        }
        return false;
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::WriteImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->WriteImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> DefaultChannelHandlerContext<T>::WriteImmediately(Wrapper &&msg) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ChannelHandlerMask::kWrite));
        if (raw == nullptr)
            co_return;

        if (auto *next = dynamic_cast<DefaultChannelHandlerContext *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelOutboundHandler<T> *>(next->GetHandler())) {
                co_await handler->Write(next, std::move(msg));
            }
        }
    }
}
