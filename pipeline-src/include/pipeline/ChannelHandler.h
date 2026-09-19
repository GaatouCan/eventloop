#pragma once

#include "PipelineHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API ChannelHandler : public PipelineHandler {

    public:
        ChannelHandler();
        ~ChannelHandler() override;
    };
}
