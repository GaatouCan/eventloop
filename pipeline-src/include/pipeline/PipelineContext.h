#pragma once

#include "PippelineHandler.h"


namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class Pipeline;

    template<PipelineHandlerType T>
    class PipelineContext {

    public:
        using HandlerType = kClearType<T>;

        PipelineContext() = default;
        virtual ~PipelineContext() = default;

        [[nodiscard]] virtual Pipeline<HandlerType> *GetPipeline() const = 0;

        virtual void Fire() = 0;
        [[nodiscard]] virtual bool IsFired() const = 0;
    };

}
