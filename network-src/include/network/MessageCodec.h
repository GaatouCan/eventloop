#pragma once

#include "AbstractChannel.h"
#include "ChannelDeluxeHandler.h"
#include "ChannelHandlerContext.h"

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

        [[nodiscard]] int GetOutboundMask() const override;
        [[nodiscard]] int GetInboundMask() const override;

        void ChannelActive(ChannelHandlerContext<T> *ctx) override;
        void ChannelInactive(ChannelHandlerContext<T> *ctx) override;
        void HandleErrorCode(ChannelHandlerContext<T> *ctx, std::error_code ec) override;
        void CaughtException(ChannelHandlerContext<T> *ctx, const exception &e) override;

        awaitable<void> ChannelRead(ChannelHandlerContext<T> *ctx, Wrapper &&msg) override;
        awaitable<void> Write(ChannelHandlerContext<T> *ctx, Wrapper &&msg) override;

    protected:
        virtual awaitable<tuple<error_code, Wrapper>> Decode(ChannelHandlerContext<T> *ctx) = 0;
        virtual awaitable<tuple<error_code>> Encode(ChannelHandlerContext<T> *ctx, Wrapper &&msg) = 0;
    };

    template<MessageType T>
    MessageCodec<T>::MessageCodec() = default;

    template<MessageType T>
    MessageCodec<T>::~MessageCodec() = default;

    template<MessageType T>
    int MessageCodec<T>::GetOutboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kWrite);
    }

    template<MessageType T>
    int MessageCodec<T>::GetInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kRead);
    }

    template<MessageType T>
    void MessageCodec<T>::ChannelActive(ChannelHandlerContext<T> *) {
    }

    template<MessageType T>
    void MessageCodec<T>::ChannelInactive(ChannelHandlerContext<T> *) {
    }

    template<MessageType T>
    void MessageCodec<T>::HandleErrorCode(ChannelHandlerContext<T> *, std::error_code) {
    }

    template<MessageType T>
    void MessageCodec<T>::CaughtException(ChannelHandlerContext<T> *, const exception &) {
    }

    template<MessageType T>
    awaitable<void> MessageCodec<T>::ChannelRead(ChannelHandlerContext<T> *ctx, Wrapper &&) {
        auto [ec, msg] = co_await this->Decode(ctx);
        if (ec) {
            // auto *ch = ctx->GetChannel();
            // SPDLOG_ERROR(
            //     "Channel[{}-{}] decode message with error code: {}",
            //     ch->GetRemoteAddress().to_string(),
            //     ch->GetRemotePort(),
            //     ec.message().c_str()
            // );
            ctx->FireErrorCode(ec);
            co_return;
        }

        co_await ctx->FireChannelRead(std::move(msg));
    }

    template<MessageType T>
    awaitable<void> MessageCodec<T>::Write(ChannelHandlerContext<T> *ctx, Wrapper &&msg) {
        const auto [ec] = co_await this->Encode(ctx, std::move(msg));
        if (ec) {
            // auto *ch = ctx->GetChannel();
            // SPDLOG_ERROR(
            //     "Channel[{}-{}] decode message with error code: {}",
            //     ch->GetRemoteAddress().to_string(),
            //     ch->GetRemotePort(),
            //     ec.message().c_str()
            // );
            ctx->FireErrorCode(ec);
            co_return;
        }
    }
}
