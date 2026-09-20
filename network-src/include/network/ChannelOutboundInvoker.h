#pragma once

#include "Packet.h"


namespace uranus::network {

    template<PacketType T>
    class ChannelOutboundInvoker {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        virtual void Disconnect() = 0;
        virtual void SendPacket(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelOutboundInvoker<T>::ChannelOutboundInvoker() = default;

    template<PacketType T>
    ChannelOutboundInvoker<T>::~ChannelOutboundInvoker() = default;
}
