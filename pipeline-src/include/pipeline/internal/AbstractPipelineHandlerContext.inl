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
    AbstractPipelineHandlerContext<T>::AbstractPipelineHandlerContext(AbstractPipelineHandlerContext &&rhs) noexcept
        : pipeline_(rhs.pipeline_) {
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T> &AbstractPipelineHandlerContext<T>::operator=(AbstractPipelineHandlerContext &&rhs) noexcept {
        return *this;
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T> *AbstractPipelineHandlerContext<T>::FindNextPipelineContext(const int mask) {
        return pipeline_->FindNextInboundContext(mask, this);
    }

    template<PipelineHandlerType T>
    AbstractPipelineHandlerContext<T> *AbstractPipelineHandlerContext<T>::FindPreviousOutboundContext(const int mask) {
        return pipeline_->FindPreviousOutboundContext(mask, this);
    }
}
