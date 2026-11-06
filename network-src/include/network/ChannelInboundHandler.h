#pragma once

#include "ChannelHandler.h"

#include <exception>
#include <system_error>
#include <asio/awaitable.hpp>

namespace uranus::network {

    using asio::awaitable;
    using std::exception;

    template<MessageType T>
    class ChannelHandlerContext;

    template<MessageType T>
    class ChannelInboundHandler : public virtual ChannelHandler<T> {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;

        ChannelInboundHandler();
        ~ChannelInboundHandler() override;

        [[nodiscard]] int GetOutboundMask() const override { return 0; }

        virtual void ChannelActive(ChannelHandlerContext<T> *ctx) = 0;
        virtual void ChannelInactive(ChannelHandlerContext<T> *ctx) = 0;

        virtual awaitable<void> ChannelRead(ChannelHandlerContext<T> *ctx, Wrapper &&msg) = 0;

        virtual void HandleErrorCode(ChannelHandlerContext<T> *ctx, std::error_code ec) = 0;
        virtual void CaughtException(ChannelHandlerContext<T> *ctx, const exception &e) = 0;
    };

    template<MessageType T>
    ChannelInboundHandler<T>::ChannelInboundHandler() = default;

    template<MessageType T>
    ChannelInboundHandler<T>::~ChannelInboundHandler() = default;
}
