#pragma once

#include "PippelineHandler.h"

namespace uranus::pipeline {

    class PIPELINE_API PipelineInboundHandler : public virtual PipelineHandler {

    public:
        PipelineInboundHandler();
        ~PipelineInboundHandler() override;

        [[nodiscard]] virtual int GetInboundMask() const = 0;
    };

}
