#pragma once

#include "PipelineContext.h"
#include "ChannelHandler.h"

namespace uranus::pipeline {

    class ChannelPipeline;

    class PIPELINE_API ChannelPipelineContext : public virtual PipelineContext<ChannelHandler> {

    public:
        ChannelPipelineContext();
        ~ChannelPipelineContext() override;
    };
}
