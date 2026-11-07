#pragma once

#include "Channel.h"
#include "ChannelPipeline.h"
#include "common.h"

#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/experimental/awaitable_operators.hpp>
#include <common/DefaultAttributeMap.h>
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


    template<MessageType T>
    class AbstractChannel : public Channel<T>, public DefaultAttributeMap, public enable_shared_from_this<AbstractChannel<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        AbstractChannel() = delete;

        explicit AbstractChannel(TcpSocket &&socket, size_t buf_size = 1024);
        ~AbstractChannel() override;

        DISABLE_COPY_MOVE(AbstractChannel)

        [[nodiscard]] IPAddress GetRemoteAddress() const override;
        [[nodiscard]] uint16_t GetRemotePort() const override;

        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const override;

        TcpSocket *GetSocket() noexcept override;

        [[nodiscard]] ChannelPipeline<T> *GetPipeline() const override;

        template<class Type, class... Args>
        requires std::derived_from<Type, ChannelPipeline<T>>
        void SetPipeline(Args&&... args);

        void Write(Type *msg) override;
        void Write(Wrapper &&msg) override;

        awaitable<void> WriteImmediately(Type *msg) override;
        awaitable<void> WriteImmediately(Wrapper &&msg) override;

    private:
        void Connect() override;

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

    template<MessageType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket, size_t buf_size)
        : socket_(std::move(socket)),
          output_(socket_.get_executor(), buf_size) {
    }

    template<MessageType T>
    AbstractChannel<T>::~AbstractChannel() = default;

    template<MessageType T>
    IPAddress AbstractChannel<T>::GetRemoteAddress() const {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().address();
#else
        return socket_.remote_endpoint().address();
#endif
    }

    template<MessageType T>
    uint16_t AbstractChannel<T>::GetRemotePort() const {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().port();
#else
        return socket_.remote_endpoint().port();
#endif
    }

    template<MessageType T>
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

    template<MessageType T>
    void AbstractChannel<T>::Disconnect() {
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
                self->pipeline_->FireChannelInactive();
            }
        });
    }

    template<MessageType T>
    bool AbstractChannel<T>::IsRunning() const {
        return !closed_.test(std::memory_order_acquire);
    }

    template<MessageType T>
    TcpSocket *AbstractChannel<T>::GetSocket() noexcept {
        return &socket_;
    }

    template<MessageType T>
    ChannelPipeline<T> *AbstractChannel<T>::GetPipeline() const {
        return pipeline_.get();
    }

    template<MessageType T>
    template<class Type, class ... Args>
    requires std::derived_from<Type, ChannelPipeline<T>>
    void AbstractChannel<T>::SetPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Type>(std::forward<Args>(args)...);
    }

    template<MessageType T>
    void AbstractChannel<T>::Write(Type *msg) {
        if (msg == nullptr)
            return;

        Wrapper wrapper(msg);
        this->Write(std::move(wrapper));
    }

    template<MessageType T>
    void AbstractChannel<T>::Write(Wrapper &&msg) {
        if (msg == nullptr)
            return;

        if (this->IsRunning()) {
            const auto res = output_.try_send_via_dispatch(error_code{}, std::move(msg));
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::WriteImmediately(Type *msg) {
        if (msg == nullptr)
            co_return;

        Wrapper wrapper(msg);
        co_await this->WriteImmediately(std::move(wrapper));
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::WriteImmediately(Wrapper &&msg) {
        try {
            co_await pipeline_->WriteImmediately(std::move(msg));
        } catch (exception &e) {
            try {
                pipeline_->FireExceptionCaught(e);
            } catch (...) {
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->GetRemoteAddress().to_string(), this->GetRemotePort()
                );
            }
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::ReadLoop() {
        try {
            while (this->IsRunning()) {
                co_await pipeline_->FireChannelRead(nullptr);
            }
        } catch (exception &e) {
            try {
                pipeline_->FireExceptionCaught(e);
            } catch (...) {
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->GetRemoteAddress().to_string(), this->GetRemotePort()
                );
            }
            this->Disconnect();
        }
    }

    template<MessageType T>
    awaitable<void> AbstractChannel<T>::WriteLoop() {
        try {
            while (this->IsRunning()) {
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
                SPDLOG_ERROR(
                    "Channel[{}-{}] pipeline can not handle exception",
                    this->GetRemoteAddress().to_string(), this->GetRemotePort()
                );
            }
            this->Disconnect();
        }
    }
}
