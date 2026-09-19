#pragma once

#include "pipeline/AbstractPipelineContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T>
    AbstractPipelineContext<T>::AbstractPipelineContext(AbstractPipeline<T> *pipeline)
        : pipeline_(pipeline) {
    }

    template<PipelineHandlerType T>
    AbstractPipelineContext<T>::~AbstractPipelineContext() = default;

    template<PipelineHandlerType T>
    Pipeline<T> *AbstractPipelineContext<T>::GetPipeline() const {
        return pipeline_;
    }

    template<PipelineHandlerType T>
    AbstractPipelineContext<T> *AbstractPipelineContext<T>::FindNextPipelineContext() {
        return pipeline_->FindNextInboundContext(this);
    }

    template<PipelineHandlerType T>
    AbstractPipelineContext<T> *AbstractPipelineContext<T>::FindPreviousOutboundContext() {
        return pipeline_->FindPreviousOutboundContext(this);
    }
}
