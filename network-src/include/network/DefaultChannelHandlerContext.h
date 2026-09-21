#pragma once

#include "ChannelHandlerContext.h"
#include "AbstractChannel.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::network {

    using pipeline::DefaultFixedHandlerContext;
    using std::string;

    template<PacketType T>
    class ChannelPipeline;

    template<PacketType T>
    class DefaultChannelHandlerContext : public ChannelHandlerContext<T>, public DefaultFixedHandlerContext<ChannelHandler<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        DefaultChannelHandlerContext(ChannelPipeline<T> *pipeline, size_t index, string name, ChannelHandler<T> *handle);
        ~DefaultChannelHandlerContext() override;

        DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept;
        DefaultChannelHandlerContext &operator=(DefaultChannelHandlerContext &&rhs) noexcept;

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;

        void FireChannelActive() override;
        void FireChannelInactive() override;

        void FireExceptionCaught(const exception &) override;

        awaitable<void> FireChannelRead(Wrapper &&pkt) override;

        void Connect() override;
        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const override;

        awaitable<void> WriteImmediately(Type *pkt) override;
        awaitable<void> WriteImmediately(Wrapper &&pkt) override;
    };

    template<PacketType T>
    DefaultChannelHandlerContext<T>::DefaultChannelHandlerContext(
        ChannelPipeline<T> *pipeline,
        size_t index,
        string name,
        ChannelHandler<T> *handle
    ) : DefaultFixedHandlerContext<ChannelHandler<T> >(pipeline, index, std::move(name), handle) {
    }

    template<PacketType T>
    DefaultChannelHandlerContext<T>::~DefaultChannelHandlerContext() = default;

    template<PacketType T>
    DefaultChannelHandlerContext<T>::DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept
        : DefaultFixedHandlerContext<ChannelHandler<T> >(std::move(rhs)) {
    }

    template<PacketType T>
    DefaultChannelHandlerContext<T> &DefaultChannelHandlerContext<T>::operator=(
        DefaultChannelHandlerContext &&rhs
    ) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext<ChannelHandler<T> >::operator=(std::move(rhs));
        }
        return *this;
    }

    template<PacketType T>
    AbstractChannel<T> *DefaultChannelHandlerContext<T>::GetChannel() const {
        if (auto *pipeline = dynamic_cast<ChannelPipeline<T> *>(this->GetPipeline())) {
            return pipeline->GetChannel();
        }
        return nullptr;
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::FireChannelActive() {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::FireChannelInactive() {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::FireExceptionCaught(const exception &) {
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelHandlerContext<T>::FireChannelRead(Wrapper &&pkt) {
        // TODO
        co_return;
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::Connect() {
        // Do nothing
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::Disconnect() {
        const auto *ch = this->GetChannel();
        if (ch != nullptr) {
            return ch->Disconnect();
        }
    }

    template<PacketType T>
    bool DefaultChannelHandlerContext<T>::IsRunning() const {
        const auto *ch = this->GetChannel();
        if (ch != nullptr) {
            return ch->IsRunning();
        }
        return false;
    }

    template<PacketType T>
    awaitable<void> DefaultChannelHandlerContext<T>::WriteImmediately(Type *pkt) {
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelHandlerContext<T>::WriteImmediately(Wrapper &&pkt) {
        // TODO
    }
}
