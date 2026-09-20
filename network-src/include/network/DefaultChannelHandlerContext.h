#pragma once

#include "ChannelHandlerContext.h"

#include <pipeline/DefaultFixedHandlerContext.h>

namespace uranus::network {

    using pipeline::DefaultFixedHandlerContext;
    using std::string;

    template<PacketType T>
    class ChannelPipeline;

    template<PacketType T>
    class DefaultChannelHandlerContext : public ChannelHandlerContext<T>, public DefaultFixedHandlerContext<ChannelHandler<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        DefaultChannelHandlerContext(ChannelPipeline<T> *pipeline, size_t index, string name, ChannelHandler<T> *handle);
        ~DefaultChannelHandlerContext() override;

        DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept;
        DefaultChannelHandlerContext &operator=(DefaultChannelHandlerContext &&rhs) noexcept;

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;

        void FireChannelActive() override;
        void FireChannelInactive() override;

        void FireErrorCode(error_code ec) override;
        void FireExceptionCaught(const exception &) override;

        awaitable<void> FirePacketReceived(Wrapper &&pkt) override;

        void Connect() override;
        void Disconnect() override;

        [[nodiscard]] bool IsRunning() const override;

        void SendPacket(Type *pkt) override;
        void SendPacket(Wrapper &&pkt) override;
    };
}
