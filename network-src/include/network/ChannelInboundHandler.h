#pragma once

#include "ChannelHandler.h"

#include <asio/awaitable.hpp>
#include <exception>

namespace uranus::network {

    using asio::awaitable;
    using std::exception;

    template<PacketType T>
    class ChannelHandlerContext;

    template<PacketType T>
    class ChannelInboundHandler : public virtual ChannelHandler<T> {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelInboundHandler();
        ~ChannelInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void ChannelActive(ChannelHandlerContext<T> *ctx) = 0;
        virtual void ChannelInactive(ChannelHandlerContext<T> *ctx) = 0;

        virtual awaitable<void> ChannelRead(ChannelHandlerContext<T> *ctx, Wrapper &&pkt) = 0;

        virtual void CaughtException(ChannelHandlerContext<T> *ctx, const exception &e) = 0;
    };

    template<PacketType T>
    ChannelInboundHandler<T>::ChannelInboundHandler() = default;

    template<PacketType T>
    ChannelInboundHandler<T>::~ChannelInboundHandler() = default;
}
