#pragma once

#include "pipeline/AbstractPipelineHandlerContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T>::AbstractPipelineHandlerContext(AbstractPipeline<T> *pipeline)
        : pipeline_(pipeline) {
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T>::~AbstractPipelineHandlerContext() = default;

    template<PipelineHandlerType T>
    Pipeline<T> *AbstractPipelineHandlerContext<T>::GetPipeline() const {
        return pipeline_;
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T> *AbstractPipelineHandlerContext<T>::FindNextPipelineContext() {
        return pipeline_->FindNextInboundContext(this);
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T> *AbstractPipelineHandlerContext<T>::FindPreviousOutboundContext() {
        return pipeline_->FindPreviousOutboundContext(this);
    }
}
