#pragma once

#include "ChannelPipeline.h"

#include <common/DefaultAttributeMap.h>

#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/experimental/awaitable_operators.hpp>
#include <asio/experimental/concurrent_channel.hpp>
#include <spdlog/spdlog.h>

namespace uranus::network {

    using std::atomic_flag;
    using std::unique_ptr;
    using std::make_unique;
    using std::enable_shared_from_this;
    using std::error_code;
    using std::exception;
    using asio::co_spawn;
    using asio::detached;
    using namespace asio::experimental::awaitable_operators;
    using common::DefaultAttributeMap;


    template<MessageType T>
    class AbstractChannel : public Channel<T>, public DefaultAttributeMap, public enable_shared_from_this<AbstractChannel<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        AbstractChannel() = delete;

        explicit AbstractChannel(TcpSocket &&socket, size_t buf_size = 1024);
        ~AbstractChannel() override;

        DISABLE_COPY_MOVE(AbstractChannel)

        [[nodiscard]] asio::ip::address getRemoteAddress() const override;
        [[nodiscard]] uint16_t getRemotePort() const override;

        void disconnect() override;

        [[nodiscard]] bool isRunning() const override;

        TcpSocket *socket() noexcept override;

        [[nodiscard]] ChannelPipeline<T> *pipeline() const override;

        template<class Type, class... Args>
        requires std::derived_from<Type, ChannelPipeline<T>>
        void setPipeline(Args&&... args);

        void write(Type *msg) override;
        void write(Wrapper &&msg) override;

        awaitable<void> writeImmediately(Type *msg) override;
        awaitable<void> writeImmediately(Wrapper &&msg) override;

    private:
        void connect() override;

    protected:
#ifdef URANUS_SSL
        virtual awaitable<error_code> handshake() = 0;
#endif

        awaitable<void> readLoop();
        awaitable<void> writeLoop();

    private:
        TcpSocket socket_;
        atomic_flag closed_;

        default_token::as_default_on_t<asio::experimental::concurrent_channel<void(std::error_code, Wrapper)>> output_;
        unique_ptr<ChannelPipeline<T>> pipeline_;
    };

    template<MessageType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket, size_t buf_size)
        : socket_(std::move(socket)),
          output_(socket_.get_executor(), buf_size) {
    }

    template<MessageType T>
    AbstractChannel<T>::~AbstractChannel() = default;

    template<MessageType T>
    asio::ip::address AbstractChannel<T>::getRemoteAddress() const {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().address();
#else
        return socket_.remote_endpoint().address();
#endif
    }

    template<MessageType T>
    uint16_t AbstractChannel<T>::getRemotePort() const {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().port();
#else
        return socket_.remote_endpoint().port();
#endif
    }

    template<MessageType T>
    void AbstractChannel<T>::connect() {
        if (pipeline_ == nullptr)
            throw std::runtime_error("Channel pipeline is nullptr");

        co_spawn(socket_.get_executor(), [self = this->shared_from_this()]() -> awaitable<void> {
#ifdef URANUS_SSL
            if (const auto ec = co_await self->handshake()) {
                self->disconnect();
                co_return;
            }
#endif

            self->pipeline_->fireChannelActive();
            co_await (self->readLoop() && self->writeLoop());
        }, detached);
    }

    template<MessageType T>
    void AbstractChannel<T>::disconnect() {
        if (closed_.test_and_set(std::memory_order_acq_rel))
            return;

        asio::dispatch(socket_.get_executor(), [self = this->shared_from_this()] {
    #ifdef URANUS_SSL
            self->socket_.next_layer().close();
    #else
            self->socket_.close();
    #endif

            self->output_.cancel();
            self->output_.close();

            if (self->pipeline_ != nullptr) {
                self->pipeline_->fireChannelInactive();
            }
        });
    }

    template<MessageType T>
    bool AbstractChannel<T>::isRunning() const {
        return !closed_.test(std::memory_order_acquire);
    }

    template<MessageType T>
    TcpSocket *AbstractChannel<T>::socket() noexcept {
        return &socket_;
    }

    template<MessageType T>
    ChannelPipeline<T> *AbstractChannel<T>::pipeline() const {
        return pipeline_.get();
    }

    template<MessageType T>
    template<class Type, class ... Args>
    requires std::derived_from<Type, ChannelPipeline<T>>
    void AbstractChannel<T>::setPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Type>(std::forward<Args>(args)...);
    }

    template<MessageType T>
    void AbstractChannel<T>::write(Type *msg) {
        if (msg == nullptr)
            return;

        Wrapper wrapper(msg);
        this->write(std::move(wrapper));
    }

    template<MessageType T>
    void AbstractChannel<T>::write(Wrapper &&msg) {
        if (msg == nullptr)
            return;

        if (this->isRunning()) {
            const auto res = output_.try_send(error_code{}, std::move(msg));
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::writeImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->writeImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::writeImmediately(Wrapper &&msg) {
        try {
            co_await pipeline_->writeImmediately(std::move(msg));
        } catch (exception &e) {
            try {
                pipeline_->fireException(e);
            } catch (...) {
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->getRemoteAddress().to_string(), this->getRemotePort()
                );
            }
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::readLoop() {
        try {
            while (this->isRunning()) {
                co_await pipeline_->fireChannelRead(nullptr);
            }
        } catch (exception &e) {
            try {
                pipeline_->fireException(e);
            } catch (...) {
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->getRemoteAddress().to_string(), this->getRemotePort()
                );
            }
            this->disconnect();
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::writeLoop() {
        try {
            while (this->isRunning()) {
                auto [ec, handle] = co_await output_.async_receive();

                if (ec == asio::error::operation_aborted ||
                    ec == asio::experimental::error::channel_cancelled ||
                    ec == asio::experimental::error::channel_closed) {
                    break;
                }

                if (ec) {
                    this->disconnect();
                    break;
                }

                if (handle == nullptr)
                    continue;

                co_await pipeline_->writeImmediately(std::move(handle));
            }
        } catch (exception &e) {
            try {
                pipeline_->fireException(e);
            } catch (...) {
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->getRemoteAddress().to_string(), this->getRemotePort()
                );
            }
            this->disconnect();
        }
    }
}
