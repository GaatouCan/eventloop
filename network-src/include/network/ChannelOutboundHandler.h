#pragma once

#include "network/ChannelHandler.h"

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

        [[nodiscard]] int getInboundMask() const override { return 0; }

        virtual awaitable<void> write(ChannelHandlerContext<T> *ctx, Wrapper &&msg) = 0;
    };

    template<MessageType T>
    ChannelOutboundHandler<T>::ChannelOutboundHandler() = default;

    template<MessageType T>
    ChannelOutboundHandler<T>::~ChannelOutboundHandler() = default;
}
