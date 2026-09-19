#pragma once

#include "ChannelPipeline.h"
#include "DefaultFixedPipeline.h"
#include "DefaultChannelPipelineHandlerContext.h"


namespace uranus::pipeline {

    class PIPELINE_API DefaultChannelPipeline : public ChannelPipeline, public DefaultFixedPipeline<DefaultChannelPipelineHandlerContext> {

    };
}
