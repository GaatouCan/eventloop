#pragma once

#include "Packet.h"

#include <system_error>

namespace uranus::network {


    template<PacketType T>
    class ChannelInboundInvoker {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelInboundInvoker();
        virtual ~ChannelInboundInvoker();

        virtual void FireChannelActive() = 0;
        virtual void FireChannelInactive() = 0;

        virtual void FireErrorCode(std::error_code ec) = 0;
        virtual void FireExceptionCaught(const std::exception &) = 0;

        virtual void FirePacketReceived(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelInboundInvoker<T>::ChannelInboundInvoker() = default;

    template<PacketType T>
    ChannelInboundInvoker<T>::~ChannelInboundInvoker() = default;
}
