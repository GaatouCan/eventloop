#pragma once

#include "network/Message.h"

#include <pipeline/PipelineHandler.h>


namespace uranus::network {

    using pipeline::PipelineHandler;

    enum class ChannelHandlerMask {
        kActive = 1,
        kInactive = 1 << 1,
        kRead = 1 << 2,

        kErrorCode = 1 << 9,
        kException = 1 << 10,

        kWrite = 1 << 11,
    };

    template<MessageType T>
    class ChannelHandler : public PipelineHandler {

    public:
        using Wrapper = MessageTraits<T>::Wrapper;
    };
}
