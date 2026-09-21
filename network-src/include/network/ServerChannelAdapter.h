#pragma once

#include "AbstractChannel.h"

namespace uranus::network {
    template<MessageType T>
    class ServerChannelAdapter : public AbstractChannel<T> {

    public:
        explicit ServerChannelAdapter(TcpSocket &&socket, size_t outputSize = 1024);
        ~ServerChannelAdapter() override;

    protected:
#ifdef URANUS_SSL
        awaitable<error_code> Handshake() override;
#endif
    };

#ifdef URANUS_SSL
    template<MessageType T>
    ServerChannelAdapter<T>::ServerChannelAdapter(TcpSocket &&socket, size_t outputSize)
        : AbstractChannel<T>(std::move(socket), outputSize) {

    }

    template<MessageType T>
    ServerChannelAdapter<T>::~ServerChannelAdapter() = default;

    template<MessageType T>
    awaitable<error_code> ServerChannelAdapter<T>::Handshake() {
        const auto [ec] = co_await this->GetSocket()->async_handshake(asio::ssl::stream_base::server);
        co_return ec;
    }
#endif
}
