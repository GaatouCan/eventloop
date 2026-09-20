#pragma once

#include "ChannelHandler.h"

namespace uranus::network {

    template<PacketType T>
    class ChannelOutboundInvoker {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        virtual void Connect() = 0;
        virtual void Disconnect() = 0;

        [[nodiscard]] virtual bool IsRunning() const = 0;

        virtual void SendPacket(Type *) = 0;
        virtual void SendPacket(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelOutboundInvoker<T>::ChannelOutboundInvoker() = default;

    template<PacketType T>
    ChannelOutboundInvoker<T>::~ChannelOutboundInvoker() = default;
}
