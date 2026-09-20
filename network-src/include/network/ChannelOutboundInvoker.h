#pragma once

#include "ChannelHandler.h"

#include <pipeline/Pipeline.h>

namespace uranus::network {

    using pipeline::Pipeline;

    template<PacketType T>
    class ChannelOutboundInvoker {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;
        using PipelineType = Pipeline<ChannelHandler<T>>;

        ChannelOutboundInvoker();
        virtual ~ChannelOutboundInvoker();

        [[nodiscard]] virtual PipelineType *GetPipeline() const = 0;

        virtual void Disconnect() = 0;

        virtual void SendPacket(Type *) = 0;
        virtual void SendPacket(Wrapper &&) = 0;
    };

    template<PacketType T>
    ChannelOutboundInvoker<T>::ChannelOutboundInvoker() = default;

    template<PacketType T>
    ChannelOutboundInvoker<T>::~ChannelOutboundInvoker() = default;
}
