#pragma once

#include "network/AbstractChannel.h"
#include "network/ChannelDeluxeHandler.h"
#include "network/ChannelHandlerContext.h"

#include <system_error>
#include <tuple>
#include <spdlog/spdlog.h>

namespace uranus::network {

    using std::tuple;
    using std::error_code;

    template<MessageType T>
    class MessageCodec : public ChannelDeluxeHandler<T> {

    public:
        using Type = kClearType<T>;
        using Wrapper = MessageTraits<T>::Wrapper;

        MessageCodec();
        ~MessageCodec() override;

        [[nodiscard]] int getOutboundMask() const override;
        [[nodiscard]] int getInboundMask() const override;

        void channelActive(ChannelHandlerContext<T> *ctx) override;
        void channelInactive(ChannelHandlerContext<T> *ctx) override;
        void handleErrorCode(ChannelHandlerContext<T> *ctx, std::error_code ec) override;
        void caughtException(ChannelHandlerContext<T> *ctx, const exception &e) override;

        awaitable<void> channelRead(ChannelHandlerContext<T> *ctx, Wrapper &&msg) override;
        awaitable<void> write(ChannelHandlerContext<T> *ctx, Wrapper &&msg) override;

    protected:
        virtual awaitable<tuple<error_code, Wrapper>> decode(ChannelHandlerContext<T> *ctx) = 0;
        virtual awaitable<tuple<error_code>> encode(ChannelHandlerContext<T> *ctx, Wrapper &&msg) = 0;
    };

    template<MessageType T>
    MessageCodec<T>::MessageCodec() = default;

    template<MessageType T>
    MessageCodec<T>::~MessageCodec() = default;

    template<MessageType T>
    int MessageCodec<T>::getOutboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kWrite);
    }

    template<MessageType T>
    int MessageCodec<T>::getInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kRead);
    }

    template<MessageType T>
    void MessageCodec<T>::channelActive(ChannelHandlerContext<T> *) {
    }

    template<MessageType T>
    void MessageCodec<T>::channelInactive(ChannelHandlerContext<T> *) {
    }

    template<MessageType T>
    void MessageCodec<T>::handleErrorCode(ChannelHandlerContext<T> *, std::error_code) {
    }

    template<MessageType T>
    void MessageCodec<T>::caughtException(ChannelHandlerContext<T> *, const exception &) {
    }

    template<MessageType T>
    awaitable<void> MessageCodec<T>::channelRead(ChannelHandlerContext<T> *ctx, Wrapper &&) {
        auto [ec, msg] = co_await this->decode(ctx);
        if (ec) {
            // auto *ch = ctx->GetChannel();
            // SPDLOG_ERROR(
            //     "Channel[{}-{}] decode message with error code: {}",
            //     ch->GetRemoteAddress().to_string(),
            //     ch->GetRemotePort(),
            //     ec.message().c_str()
            // );
            ctx->fireErrorCode(ec);
            co_return;
        }

        co_await ctx->fireChannelRead(std::move(msg));
    }

    template<MessageType T>
    awaitable<void> MessageCodec<T>::write(ChannelHandlerContext<T> *ctx, Wrapper &&msg) {
        const auto [ec] = co_await this->encode(ctx, std::move(msg));
        if (ec) {
            // auto *ch = ctx->GetChannel();
            // SPDLOG_ERROR(
            //     "Channel[{}-{}] decode message with error code: {}",
            //     ch->GetRemoteAddress().to_string(),
            //     ch->GetRemotePort(),
            //     ec.message().c_str()
            // );
            ctx->fireErrorCode(ec);
            co_return;
        }
    }
}
