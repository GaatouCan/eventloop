#pragma once

#include "ChannelHandler.h"

#include <asio/awaitable.hpp>

namespace uranus::network {

    using asio::awaitable;

    template<MessageType T>
    class ChannelHandlerContext;

    template<MessageType T>
    class ChannelOutboundHandler : public virtual ChannelHandler<T> {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelOutboundHandler();
        ~ChannelOutboundHandler() override;

        [[nodiscard]] int GetInboundMask() const override { return 0; }

        virtual awaitable<void> Write(ChannelHandlerContext<T> *ctx, Wrapper &&pkt) = 0;
    };

    template<MessageType T>
    ChannelOutboundHandler<T>::ChannelOutboundHandler() = default;

    template<MessageType T>
    ChannelOutboundHandler<T>::~ChannelOutboundHandler() = default;
}
