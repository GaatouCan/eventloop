#pragma once

#include "ChannelHandler.h"

#include <asio/awaitable.hpp>

namespace uranus::network {

    using asio::awaitable;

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

        virtual void Write(Type *) {}
        virtual void Write(Wrapper &&) {}

        virtual awaitable<void> WriteImmediately(Type *) = 0;
        virtual awaitable<void> WriteImmediately(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelOutboundInvoker<T>::ChannelOutboundInvoker() = default;

    template<PacketType T>
    ChannelOutboundInvoker<T>::~ChannelOutboundInvoker() = default;
}
