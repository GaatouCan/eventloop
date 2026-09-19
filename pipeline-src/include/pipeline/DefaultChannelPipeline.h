#pragma once

#include "ChannelPipeline.h"
#include "DefaultFixedPipeline.h"
#include "DefaultChannelHandlerContext.h"


namespace uranus::pipeline {

    class PIPELINE_API DefaultChannelPipeline : public ChannelPipeline, public DefaultFixedPipeline<DefaultChannelHandlerContext> {

    };
}
