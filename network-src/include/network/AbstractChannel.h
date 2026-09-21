#pragma once

#include "Channel.h"
#include "ChannelPipeline.h"
#include "common.h"

#include <common/DefaultAttributeMap.h>
#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/experimental/awaitable_operators.hpp>

namespace uranus::network {

    using std::atomic_flag;
    using std::unique_ptr;
    using std::make_unique;
    using std::error_code;
    using std::exception;
    using asio::co_spawn;
    using asio::detached;
    using namespace asio::experimental::awaitable_operators;

    template<PacketType T>
    class AbstractChannel : public Channel<T>, public DefaultAttributeMap, public std::enable_shared_from_this<AbstractChannel<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        AbstractChannel() = delete;

        explicit AbstractChannel(TcpSocket &&socket, size_t outputSize = 0);
        ~AbstractChannel() override;

        DISABLE_COPY_MOVE(AbstractChannel)

        [[nodiscard]] IPAddress GetRemoteAddress() const noexcept override;
        [[nodiscard]] uint16_t GetRemotePort() const noexcept override;

        void Connect() override;
        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const override;

        TcpSocket *GetSocket() noexcept override;

        [[nodiscard]] ChannelPipeline<T> *GetPipeline() const override;

        template<class Type, class... Args>
        requires std::derived_from<Type, ChannelPipeline<T>>
        void SetPipeline(Args&&... args);

        void Write(Type *pkt) override;
        void Write(Wrapper &&pkt) override;

        awaitable<void> WriteImmediately(Type *pkt) override;
        awaitable<void> WriteImmediately(Wrapper &&pkt) override;

    protected:
#ifdef URANUS_SSL
        virtual awaitable<error_code> Handshake() = 0;
#endif

        awaitable<void> ReadLoop();
        awaitable<void> WriteLoop();

    private:
        TcpSocket socket_;
        atomic_flag closed_;

        ConcurrentChannel<Wrapper> output_;
        unique_ptr<ChannelPipeline<T>> pipeline_;
    };

    template<PacketType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket, size_t outputSize)
        : socket_(std::move(socket)),
          output_(socket_.get_executor(), outputSize) {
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
    void AbstractChannel<T>::Connect() {
        if (pipeline_ == nullptr)
            throw std::runtime_error("Channel pipeline is nullptr");

        co_spawn(socket_.get_executor(), [self = this->shared_from_this()]() -> awaitable<void> {
#ifdef URANUS_SSL
            if (const auto ec = co_await self->Handshake()) {
                self->Disconnect();
                co_return;
            }
#endif

            self->pipeline_->FireChannelActive();
            co_await (self->ReadLoop() && self->WriteLoop());
        }, detached);
    }

    template<PacketType T>
    void AbstractChannel<T>::Disconnect() {
        if (closed_.test_and_set(std::memory_order_acq_rel))
            return;

#ifdef URANUS_SSL
        socket_.next_layer().close();
#else
        socket_.close();
#endif

        output_.cancel();
        output_.close();

        pipeline_->FireChannelInactive();
    }

    template<PacketType T>
    bool AbstractChannel<T>::IsRunning() const {
        if (closed_.test(std::memory_order_acquire))
            return false;

#ifdef URANUS_SSL
        return socket_.next_layer().is_open();
#else
        return socket_.is_open();
#endif
    }

    template<PacketType T>
    TcpSocket *AbstractChannel<T>::GetSocket() noexcept {
        return &socket_;
    }

    template<PacketType T>
    ChannelPipeline<T> *AbstractChannel<T>::GetPipeline() const {
        return pipeline_.get();
    }

    template<PacketType T>
    template<class Type, class ... Args>
    requires std::derived_from<Type, ChannelPipeline<T>>
    void AbstractChannel<T>::SetPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Type>(this, std::forward<Args>(args)...);
    }

    template<PacketType T>
    void AbstractChannel<T>::Write(Type *pkt) {
        if (pkt == nullptr)
            return;

        Wrapper wrapper(pkt);
        this->Write(std::move(wrapper));
    }

    template<PacketType T>
    void AbstractChannel<T>::Write(Wrapper &&pkt) {
        if (pkt == nullptr)
            return;

        if (this->IsRunning() && output_.is_open()) {
            output_.try_send_via_dispatch(error_code{}, std::move(pkt));
        }
    }

    template<PacketType T>
    awaitable<void> AbstractChannel<T>::WriteImmediately(Type *pkt) {
        if (pkt == nullptr)
            co_return;

        Wrapper wrapper(pkt);
        co_await this->WriteImmediately(std::move(wrapper));
    }

    template<PacketType T>
    awaitable<void> AbstractChannel<T>::WriteImmediately(Wrapper &&pkt) {
        try {
            co_await pipeline_->WriteImmediately(std::move(pkt));
        } catch (exception &e) {
            // TODO
        }
    }

    template<PacketType T>
    awaitable<void> AbstractChannel<T>::ReadLoop() {
        try {
            while (this->IsRunning()) {
                co_await pipeline_->FireChannelRead(nullptr);
            }
        } catch (exception &e) {
            try {
                pipeline_->FireExceptionCaught(e);
            } catch (...) {
                // TODO
            }
            this->Disconnect();
        }
    }

    template<PacketType T>
    awaitable<void> AbstractChannel<T>::WriteLoop() {
        try {
            while (this->IsRunning() && output_.is_open()) {
                auto [ec, handle] = co_await output_.async_receive();

                if (ec == asio::error::operation_aborted ||
                    ec == asio::experimental::error::channel_cancelled ||
                    ec == asio::experimental::error::channel_closed) {
                    break;
                }

                if (ec) {
                    this->Disconnect();
                    break;
                }

                if (handle == nullptr)
                    continue;

                co_await pipeline_->WriteImmediately(std::move(handle));
            }
        } catch (exception &e) {
            try {
                pipeline_->FireExceptionCaught(e);
            } catch (...) {
                // TODO
            }
            this->Disconnect();
        }
    }
}
