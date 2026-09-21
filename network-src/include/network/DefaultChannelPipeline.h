#pragma once

#include "AbstractChannel.h"
#include "DefaultChannelHandlerContext.h"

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

        void FireExceptionCaught(const exception &) override;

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
        // TODO
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::FireChannelInactive() {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::FireExceptionCaught(const exception &) {
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::FireChannelRead(Wrapper &&pkt) {
        // TODO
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
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::WriteImmediately(Wrapper &&pkt) {
        // TODO
    }

    template<PacketType T>
    AbstractChannel<T> *DefaultChannelPipeline<T>::GetChannel() const {
        return channel_;
    }
}
