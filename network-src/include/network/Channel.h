#pragma once

#include "network/BaseChannel.h"
#include "network/ChannelOutboundInvoker.h"

#include <common/AttributeMap.h>

#include <asio/as_tuple.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/ip/tcp.hpp>
#ifdef URANUS_SSL
#include <asio/ssl/stream.hpp>
#endif

namespace uranus::network {

    using default_token = asio::as_tuple_t<asio::use_awaitable_t<>>;
#ifdef URANUS_SSL
    using TcpSocket = asio::ssl::stream<default_token::as_default_on_t<asio::ip::tcp::socket>>;
#else
    using TcpSocket = default_token::as_default_on_t<asio::ip::tcp::socket>;
#endif
    using TcpAcceptor = default_token::as_default_on_t<asio::ip::tcp::acceptor>;

    using common::AttributeMap;

    template<MessageType T>
    class ChannelPipeline;

    template<MessageType T>
    class Channel : public BaseChannel, public virtual AttributeMap, public ChannelOutboundInvoker<T> {

    public:
        virtual TcpSocket *socket() noexcept = 0;
        [[nodiscard]] virtual ChannelPipeline<T> *pipeline() const = 0;
    };
}
