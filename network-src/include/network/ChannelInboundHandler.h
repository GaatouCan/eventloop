#pragma once

#include "network/ChannelHandler.h"

#include <exception>
#include <system_error>
#include <asio/awaitable.hpp>

namespace uranus::network {

    using asio::awaitable;
    using std::error_code;
    using std::exception_ptr;

    template<MessageType T>
    class ChannelHandlerContext;

    template<MessageType T>
    class ChannelInboundHandler : public virtual ChannelHandler<T> {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelInboundHandler();
        ~ChannelInboundHandler() override;

        [[nodiscard]] int getOutboundMask() const override { return 0; }

        virtual void channelActive(ChannelHandlerContext<T> *ctx) = 0;
        virtual void channelInactive(ChannelHandlerContext<T> *ctx) = 0;

        virtual awaitable<void> channelRead(ChannelHandlerContext<T> *ctx, Wrapper &&msg) = 0;

        virtual void handleErrorCode(ChannelHandlerContext<T> *ctx, error_code ec) = 0;
        virtual void caughtException(ChannelHandlerContext<T> *ctx, exception_ptr ex) noexcept = 0;
    };

    template<MessageType T>
    ChannelInboundHandler<T>::ChannelInboundHandler() = default;

    template<MessageType T>
    ChannelInboundHandler<T>::~ChannelInboundHandler() = default;
}
