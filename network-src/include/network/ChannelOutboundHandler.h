#pragma once

#include "ChannelHandler.h"

#include <asio/awaitable.hpp>

namespace uranus::network {

    using asio::awaitable;

    template<PacketType T>
    class ChannelHandlerContext;

    template<PacketType T>
    class ChannelOutboundHandler : public virtual ChannelHandler<T> {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelOutboundHandler();
        ~ChannelOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual awaitable<void> Write(ChannelHandlerContext<T> *ctx, Wrapper &&pkt) = 0;
    };

    template<PacketType T>
    ChannelOutboundHandler<T>::ChannelOutboundHandler() = default;

    template<PacketType T>
    ChannelOutboundHandler<T>::~ChannelOutboundHandler() = default;
}
