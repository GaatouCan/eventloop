#pragma once

#include "network/AbstractChannel.h"

namespace uranus::network {
    template<MessageType T>
    class ServerChannelAdapter : public AbstractChannel<T> {

    public:
        explicit ServerChannelAdapter(TcpSocket &&socket, size_t buf_size = 1024);
        ~ServerChannelAdapter() override;

    protected:
#ifdef URANUS_SSL
        awaitable<error_code> handshake() override;
#endif
    };

#ifdef URANUS_SSL
    template<MessageType T>
    ServerChannelAdapter<T>::ServerChannelAdapter(TcpSocket &&socket, size_t buf_size)
        : AbstractChannel<T>(std::move(socket), buf_size) {

    }

    template<MessageType T>
    ServerChannelAdapter<T>::~ServerChannelAdapter() = default;

    template<MessageType T>
    awaitable<error_code> ServerChannelAdapter<T>::handshake() {
        const auto [ec] = co_await this->socket()->async_handshake(asio::ssl::stream_base::server);
        co_return ec;
    }
#endif
}
