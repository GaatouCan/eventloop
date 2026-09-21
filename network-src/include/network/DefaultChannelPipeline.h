#pragma once

#include "AbstractChannel.h"
#include "DefaultChannelHandlerContext.h"
#include "ChannelInboundHandler.h"
#include "ChannelOutboundHandler.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::network {

    using pipeline::DefaultFixedPipeline;

    template<PacketType T>
    class DefaultChannelPipeline : public ChannelPipeline<T>, public DefaultFixedPipeline<DefaultChannelHandlerContext<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        explicit DefaultChannelPipeline(AbstractChannel<T> *channel);
        ~DefaultChannelPipeline() override;

        void FireChannelActive() override;
        void FireChannelInactive() override;

        void FireExceptionCaught(const exception &e) override;

        awaitable<void> FireChannelRead(Wrapper &&pkt) override;

        void Connect() override;
        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const override;

        awaitable<void> WriteImmediately(Type *pkt) override;
        awaitable<void> WriteImmediately(Wrapper &&pkt) override;

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;

    private:
        AbstractChannel<T> * const channel_;
    };

    template<PacketType T>
    DefaultChannelPipeline<T>::DefaultChannelPipeline(AbstractChannel<T> *channel)
        : channel_(channel) {
    }

    template<PacketType T>
    DefaultChannelPipeline<T>::~DefaultChannelPipeline() = default;

    template<PacketType T>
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

    template<PacketType T>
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

    template<PacketType T>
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

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::FireChannelRead(Wrapper &&pkt) {
        auto *raw = this->FindNextInboundContext(static_cast<int>(ChannelHandlerMask::kRead), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelInboundHandler<T> *>(ctx->GetHandler())) {
                co_await handler->ChannelRead(ctx, (pkt == nullptr) ? nullptr : std::move(pkt));
            }
        }

        co_return;
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::Connect() {
        // Do nothing
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::Disconnect() {
        channel_->Disconnect();
    }

    template<PacketType T>
    bool DefaultChannelPipeline<T>::IsRunning() const {
        return channel_->IsRunning();
    }

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::WriteImmediately(Type *pkt) {
        if (pkt == nullptr)
            co_return;

        Wrapper wrapper(pkt);
        co_await this->WriteImmediately(std::move(wrapper));
    }

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::WriteImmediately(Wrapper &&pkt) {
        auto *raw = this->FindPreviousOutboundContext(static_cast<int>(ChannelHandlerMask::kWrite), nullptr);
        if (raw == nullptr)
            co_return;

        if (auto *ctx = dynamic_cast<DefaultChannelHandlerContext<T> *>(raw)) {
            if (auto *handler = dynamic_cast<ChannelOutboundHandler<T> *>(ctx->GetHandler())) {
                co_await handler->Write(ctx, std::move(pkt));
            }
        }
    }

    template<PacketType T>
    AbstractChannel<T> *DefaultChannelPipeline<T>::GetChannel() const {
        return channel_;
    }
}
