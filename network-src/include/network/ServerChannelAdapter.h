#pragma once

#include "AbstractChannel.h"

namespace uranus::network {
    template<MessageType T>
    class ServerChannelAdapter : public AbstractChannel<T> {
    protected:
#ifdef URANUS_SSL
        awaitable<error_code> Handshake() override;
#endif
    };

#ifdef URANUS_SSL
    template<MessageType T>
    awaitable<error_code> ServerChannelAdapter<T>::Handshake() {
        const auto [ec] = co_await this->GetSocket()->async_handshake(asio::ssl::stream_base::server);
        co_return ec;
    }
#endif
}
