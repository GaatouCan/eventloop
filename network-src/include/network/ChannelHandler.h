#pragma once

#include "Message.h"

#include <pipeline/PipelineHandler.h>


namespace uranus::network {

    using pipeline::PipelineHandler;

    enum class ChannelHandlerMask {
        kActive = 1,
        kInactive = 1 << 1,
        kRead = 1 << 2,

        kException = 1 << 9,

        kWrite = 1 << 10,
    };

    template<MessageType T>
    class ChannelHandler : public PipelineHandler {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;
    };
}
