#pragma once

#include "PippelineHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API PipelineOutboundHandler : public virtual PipelineHandler {

    public:
        PipelineOutboundHandler();
        ~PipelineOutboundHandler() override;

        [[nodiscard]] virtual int GetOutboundMask() const = 0;
    };

}
