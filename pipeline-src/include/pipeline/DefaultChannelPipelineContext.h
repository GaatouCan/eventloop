#pragma once

#include "ChannelPipelineContext.h"
#include "DefaultFixedPipeline.h"

namespace uranus::pipeline {

    class PIPELINE_API DefaultChannelPipelineContext : public ChannelPipelineContext, public DefaultPipelineContext<ChannelHandler> {

    public:
        DefaultChannelPipelineContext(AbstractPipeline<ChannelHandler> *pipeline, size_t index, string name, ChannelHandler *handle);
        ~DefaultChannelPipelineContext() override;
    };
}
