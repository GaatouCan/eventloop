#pragma once

#include "network/ChannelHandler.h"

#include <asio/awaitable.hpp>


namespace uranus::network {

    using asio::awaitable;

    template<MessageType T>
    class ChannelOutboundInvoker {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        virtual void disconnect() = 0;
        [[nodiscard]] virtual bool isRunning() const = 0;

        virtual void write(Type *) {}
        virtual void write(Wrapper &&) {}

        virtual awaitable<void> writeImmediately(Type *) = 0;
        virtual awaitable<void> writeImmediately(Wrapper &&) = 0;
    };

    template<MessageType T>
    ChannelOutboundInvoker<T>::ChannelOutboundInvoker() = default;

    template<MessageType T>
    ChannelOutboundInvoker<T>::~ChannelOutboundInvoker() = default;
}
