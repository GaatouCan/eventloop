#pragma once

#include "ChannelInboundHandler.h"

namespace uranus::network {

    template<MessageType T>
    class ChannelInboundAdapter : public ChannelInboundHandler<T> {

    public:
        [[nodiscard]] int GetInboundMask() const override;

        void ChannelActive(ChannelHandlerContext<T> *ctx) override;
        void ChannelInactive(ChannelHandlerContext<T> *ctx) override;
        void HandleErrorCode(ChannelHandlerContext<T> *ctx, std::error_code ec) override;
        void CaughtException(ChannelHandlerContext<T> *ctx, const exception &e) override;
    };

    template<MessageType T>
    int ChannelInboundAdapter<T>::GetInboundMask() const {
        return static_cast<int>(ChannelHandlerMask::kRead);
    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::ChannelActive(ChannelHandlerContext<T> *ctx) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::ChannelInactive(ChannelHandlerContext<T> *ctx) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::HandleErrorCode(ChannelHandlerContext<T> *ctx, std::error_code ec) {

    }

    template<MessageType T>
    void ChannelInboundAdapter<T>::CaughtException(ChannelHandlerContext<T> *ctx, const exception &e) {

    }
}
