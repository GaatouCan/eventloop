#pragma once

#include "PipelineHandlerContext.h"
#include "ChannelHandler.h"

namespace uranus::pipeline {

    class ChannelPipeline;

    class PIPELINE_API ChannelPipelineHandlerContext : public virtual PipelineHandlerContext<ChannelHandler> {

    public:
        ChannelPipelineHandlerContext();
        ~ChannelPipelineHandlerContext() override;
    };
}
