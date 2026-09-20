#pragma once

#include "ChannelPipeline.h"
#include "DefaultChannelHandlerContext.h"

#include <pipeline/DefaultFixedPipeline.h>


namespace uranus::network {

    using pipeline::DefaultFixedPipeline;

    template<PacketType T>
    class DefaultChannelPipeline : public ChannelPipeline<T>, public DefaultFixedPipeline<DefaultChannelHandlerContext<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;

        explicit DefaultChannelPipeline(AbstractChannel<T> *channel);
        ~DefaultChannelPipeline() override;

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

        [[nodiscard]] AbstractChannel<T> *GetChannel() const override;

    private:
        AbstractChannel<T> * const channel_;
    };
}
