#pragma once

#include "network/DefaultChannelHandlerContext.h"
#include "network/AbstractChannel.h"

namespace uranus::network {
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
    void DefaultChannelHandlerContext<T>::FireErrorCode(error_code ec) {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::FireExceptionCaught(const exception &) {
        // TODO
    }

    template<PacketType T>
    awaitable<void> DefaultChannelHandlerContext<T>::FirePacketReceived(Wrapper &&pkt) {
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
    void DefaultChannelHandlerContext<T>::SendPacket(Type *pkt) {
        // TODO
    }

    template<PacketType T>
    void DefaultChannelHandlerContext<T>::SendPacket(Wrapper &&pkt) {
        // TODO
    }
}
