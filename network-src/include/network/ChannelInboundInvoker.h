#pragma once

#include "network/Message.h"

#include <exception>
#include <system_error>
#include <asio/awaitable.hpp>


namespace uranus::network {

    using asio::awaitable;
    using std::error_code;
    using std::exception_ptr;

    template<MessageType T>
    class ChannelInboundInvoker {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelInboundInvoker();
        virtual ~ChannelInboundInvoker();

        virtual void fireChannelActive() = 0;
        virtual void fireChannelInactive() = 0;

        virtual awaitable<void> fireChannelRead(Wrapper &&) = 0;

        virtual void fireErrorCode(error_code ec) = 0;
        virtual void fireException(exception_ptr ex) noexcept = 0;
    };

    template<MessageType T>
    ChannelInboundInvoker<T>::ChannelInboundInvoker() = default;

    template<MessageType T>
    ChannelInboundInvoker<T>::~ChannelInboundInvoker() = default;
}
