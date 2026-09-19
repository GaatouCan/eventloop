#pragma once

#include "FixedVectorPipelineContext.h"
#include "ChannelHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API ChannelPipelineContext : public FixedVectorPipelineContext<ChannelHandler> {

    public:
        using HandlerType = ChannelHandler;
    };
}
