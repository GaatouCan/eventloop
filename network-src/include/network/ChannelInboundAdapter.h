#pragma once

#include "network/ChannelInboundHandler.h"

namespace uranus::network {

    using std::error_code;
    using std::exception_ptr;
    template<MessageType T>
    class ChannelInboundAdapter : public ChannelInboundHandler<T> {

    public:
        [[nodiscard]] int getInboundMask() const override;

        void channelActive(ChannelHandlerContext<T> *ctx) override;
        void channelInactive(ChannelHandlerContext<T> *ctx) override;
        void handleErrorCode(ChannelHandlerContext<T> *ctx, error_code ec) override;
        void caughtException(ChannelHandlerContext<T> *ctx, exception_ptr ex) noexcept override;
    };

    template<MessageType T>
    int ChannelInboundAdapter<T>::getInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kRead);
    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::channelActive(ChannelHandlerContext<T> *ctx) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::channelInactive(ChannelHandlerContext<T> *ctx) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::handleErrorCode(ChannelHandlerContext<T> *ctx, error_code ec) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::caughtException(ChannelHandlerContext<T> *ctx, exception_ptr ex) noexcept {

    }
}
