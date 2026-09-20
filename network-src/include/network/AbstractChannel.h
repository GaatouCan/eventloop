#pragma once

#include "Channel.h"
#include "ChannelOutboundInvoker.h"

#include <common/DefaultAttributeMap.h>
#include <common/utils.h>

namespace uranus::network {

    using std::unique_ptr;
    using std::make_unique;
    using std::atomic_flag;
    using std::error_code;
    using std::exception;
    using asio::awaitable;

    inline const auto kChannelKey = AttributeKey<std::string>();

    template<PacketType T>
    class AbstractChannel : public Channel, public DefaultAttributeMap, public ChannelOutboundInvoker<T> {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;

        AbstractChannel() = delete;

        explicit AbstractChannel(TcpSocket &&socket);
        ~AbstractChannel() override;

        DISABLE_COPY_MOVE(AbstractChannel)

        [[nodiscard]] TcpSocket &GetSocket() { return socket_; }

        [[nodiscard]] IPAddress GetRemoteAddress() const noexcept override;
        [[nodiscard]] uint16_t GetRemotePort() const noexcept override;
        [[nodiscard]] std::string GetKey() const noexcept;

        void Close() override;
        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const noexcept;

    protected:
        virtual awaitable<void> ReadLoop() = 0;
        virtual awaitable<void> WriteLoop() = 0;

    protected:
        TcpSocket socket_;
        atomic_flag closed_;
    };

    template<PacketType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket)
        : socket_(std::move(socket)) {
#ifdef URANUS_SSL
        const auto key = std::format("{}-{}", socket_.next_layer().remote_endpoint().address().to_string(), utils::SystemTimePointToLonglong());
#else
        const auto key = std::format("{}-{}", socket_.remote_endpoint().address().to_string(), utils::SystemTimePointToLonglong());
#endif

        SetAttribute(kChannelKey, key);
    }

    template<PacketType T>
    AbstractChannel<T>::~AbstractChannel() = default;

    template<PacketType T>
    IPAddress AbstractChannel<T>::GetRemoteAddress() const noexcept {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().address();
#else
        return socket_.remote_endpoint().address();
#endif
    }

    template<PacketType T>
    uint16_t AbstractChannel<T>::GetRemotePort() const noexcept {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().port();
#else
        return socket_.remote_endpoint().port();
#endif
    }

    template<PacketType T>
    std::string AbstractChannel<T>::GetKey() const noexcept {
        const auto op = Attribute(kChannelKey);
        return op.value_or("null");
    }

    template<PacketType T>
    bool AbstractChannel<T>::IsRunning() const noexcept {
        if (closed_.test(std::memory_order_acquire))
            return false;

#ifdef URANUS_SSL
        return socket_.next_layer().is_open();
#else
        return socket_.is_open();
#endif
    }

    template<PacketType T>
    void AbstractChannel<T>::Close() {
        if (closed_.test_and_set(std::memory_order_acq_rel))
            return;

#ifdef URANUS_SSL
        socket_.next_layer().close();
#else
        socket_.close();
#endif
    }

    template<PacketType T>
    void AbstractChannel<T>::Disconnect() {
        this->Close();
    }
}
