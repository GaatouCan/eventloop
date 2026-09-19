#pragma once

#include "PipelineHandlerContext.h"
#include "ChannelHandler.h"

namespace uranus::pipeline {

    class ChannelPipeline;

    class PIPELINE_API ChannelHandlerContext : public virtual PipelineHandlerContext<ChannelHandler> {

    public:
        ChannelHandlerContext();
        ~ChannelHandlerContext() override;
    };
}
