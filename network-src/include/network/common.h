#pragma once

#include <asio/as_tuple.hpp>
#include <asio/strand.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/steady_timer.hpp>
#include <asio/experimental/concurrent_channel.hpp>
#include <asio/ip/tcp.hpp>
#ifdef URANUS_SSL
#include <asio/ssl/stream.hpp>
#endif

namespace uranus::network {
    using default_token = asio::as_tuple_t<asio::use_awaitable_t<>>;

    using IOContext = asio::io_context;
    using AnyIOExecutor = asio::any_io_executor;

    using IOContextStrand = asio::strand<asio::io_context::executor_type>;
    using IOContextWorkGuard = asio::executor_work_guard<asio::io_context::executor_type>;

    template<class T>
    using ConcurrentChannel = default_token::as_default_on_t<asio::experimental::concurrent_channel<void(std::error_code, T)>>;

    using TcpAcceptor = default_token::as_default_on_t<asio::ip::tcp::acceptor>;
#ifdef URANUS_SSL
    using TcpSocket = asio::ssl::stream<default_token::as_default_on_t<asio::ip::tcp::socket>>;
    using SSLContext = asio::ssl::context;
#else
    using TcpSocket = default_token::as_default_on_t<asio::ip::tcp::socket>;
#endif
    using IPAddress = asio::ip::address;

    using SocketExecutorType = TcpSocket::executor_type;
}
