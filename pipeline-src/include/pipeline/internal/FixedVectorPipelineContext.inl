#pragma once

#include "pipeline/FixedVectorPipelineContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived>::FixedVectorPipelineContext(
        PipelineType *pipeline,
        const size_t index,
        const std::string &name,
        HandlerType *handler
    ) : pipeline_(pipeline),
        index_(index),
        name_(name),
        handler_(handler) {
    }

    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived>::~FixedVectorPipelineContext() {
    }
}
