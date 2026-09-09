#pragma once

#include "PippelineHandler.h"


namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class PIPELINE_API PipelineContext {

    public:
        using HandlerType = T;

        PipelineContext() = default;
        virtual ~PipelineContext() = default;

        [[nodiscard]] virtual T *GetHandler() const = 0;

        [[nodiscard]] virtual int GetInboundMask() const = 0;
        [[nodiscard]] virtual int GetOutboundMask() const = 0;
    };

}
