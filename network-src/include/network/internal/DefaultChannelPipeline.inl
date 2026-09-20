#pragma once

#include "network/DefaultChannelPipeline.h"
#include "network/AbstractChannel.h"

namespace uranus::network {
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
    void DefaultChannelPipeline<T>::FireErrorCode(error_code ec) {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::FireExceptionCaught(const exception &) {
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelPipeline<T>::FirePacketReceived(Wrapper &&pkt) {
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
    void DefaultChannelPipeline<T>::SendPacket(Type *pkt) {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelPipeline<T>::SendPacket(Wrapper &&pkt) {
        // TODO
    }

    template<PacketType T>
    AbstractChannel<T> *DefaultChannelPipeline<T>::GetChannel() const {
        return channel_;
    }
}
