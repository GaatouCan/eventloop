#pragma once

#include "Packet.h"

#include <asio/awaitable.hpp>
#include <system_error>


namespace uranus::network {

    using asio::awaitable;
    using std::error_code;
    using std::exception;

    template<PacketType T>
    class ChannelInboundInvoker {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelInboundInvoker();
        virtual ~ChannelInboundInvoker();

        virtual void FireChannelActive() = 0;
        virtual void FireChannelInactive() = 0;

        virtual void FireErrorCode(error_code ec) = 0;
        virtual void FireExceptionCaught(const exception &) = 0;

        virtual awaitable<void> FirePacketReceived(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelInboundInvoker<T>::ChannelInboundInvoker() = default;

    template<PacketType T>
    ChannelInboundInvoker<T>::~ChannelInboundInvoker() = default;
}
