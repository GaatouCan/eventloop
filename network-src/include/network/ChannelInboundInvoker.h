#pragma once

#include "Message.h"

#include <asio/awaitable.hpp>
#include <exception>


namespace uranus::network {

    using asio::awaitable;
    using std::exception;

    template<MessageType T>
    class ChannelInboundInvoker {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelInboundInvoker();
        virtual ~ChannelInboundInvoker();

        virtual void FireChannelActive() = 0;
        virtual void FireChannelInactive() = 0;

        virtual awaitable<void> FireChannelRead(Wrapper &&) = 0;

        virtual void FireExceptionCaught(const exception &) = 0;
    };

    template<MessageType T>
    ChannelInboundInvoker<T>::ChannelInboundInvoker() = default;

    template<MessageType T>
    ChannelInboundInvoker<T>::~ChannelInboundInvoker() = default;
}
