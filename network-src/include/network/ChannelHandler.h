#pragma once

#include "Packet.h"

#include <pipeline/PipelineHandler.h>


namespace uranus::network {

    using pipeline::PipelineHandler;

    template<PacketType T>
    class ChannelHandler : public PipelineHandler {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;
    };
}
