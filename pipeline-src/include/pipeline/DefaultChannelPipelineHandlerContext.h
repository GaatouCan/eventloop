#pragma once

#include "ChannelPipelineHandlerContext.h"
#include "DefaultFixedPipeline.h"

namespace uranus::pipeline {

    class PIPELINE_API DefaultChannelPipelineHandlerContext : public ChannelPipelineHandlerContext, public DefaultFixedPipelineHandlerContext<ChannelHandler> {

    public:
        DefaultChannelPipelineHandlerContext(AbstractPipeline<ChannelHandler> *pipeline, size_t index, string name, ChannelHandler *handle);
        ~DefaultChannelPipelineHandlerContext() override;

        DefaultChannelPipelineHandlerContext(DefaultChannelPipelineHandlerContext &&rhs) noexcept;
        DefaultChannelPipelineHandlerContext &operator=(DefaultChannelPipelineHandlerContext &&rhs) noexcept;
    };
}
