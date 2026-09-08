#pragma once

#include "PippelineHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API PipelineOutboundHandler : public virtual PipelineHandler {

    public:
        PipelineOutboundHandler();
        ~PipelineOutboundHandler() override;
    };

}
