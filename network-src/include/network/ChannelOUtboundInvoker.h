#pragma once

#include "Packet.h"


namespace uranus::network {

    class NETWORK_API ChannelOutboundInvoker {

    public:
        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        virtual void Connect() = 0;
        virtual void Close() = 0;

        virtual void SendPacket(Packet *) = 0;
    };
}
