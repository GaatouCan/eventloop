#pragma once

#include "Pipeline.h"
#include "ChannelHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API ChannelPipeline : public virtual Pipeline<ChannelHandler> {

    public:
        ChannelPipeline();
        ~ChannelPipeline() override;
    };
}
