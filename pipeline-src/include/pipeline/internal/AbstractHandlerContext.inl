#pragma once

#include "pipeline/AbstractHandlerContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T>
    AbstractHandlerContext<T>::AbstractHandlerContext(AbstractPipeline<T> *pipeline)
        : pipeline_(pipeline) {
    }

    template<PipelineHandlerType T>
    AbstractHandlerContext<T>::~AbstractHandlerContext() = default;

    template<PipelineHandlerType T>
    Pipeline<T> *AbstractHandlerContext<T>::GetPipeline() const {
        return pipeline_;
    }

    template<PipelineHandlerType T>
    AbstractHandlerContext<T>::AbstractHandlerContext(AbstractHandlerContext &&rhs) noexcept
        : pipeline_(rhs.pipeline_) {
    }

    template<PipelineHandlerType T>
    AbstractHandlerContext<T> &AbstractHandlerContext<T>::operator=(AbstractHandlerContext &&rhs) noexcept {
        return *this;
    }

    template<PipelineHandlerType T>
    AbstractHandlerContext<T> *AbstractHandlerContext<T>::FindNextPipelineContext(const int mask) {
        return pipeline_->FindNextInboundContext(mask, this);
    }

    template<PipelineHandlerType T>
    AbstractHandlerContext<T> *AbstractHandlerContext<T>::FindPreviousOutboundContext(const int mask) {
        return pipeline_->FindPreviousOutboundContext(mask, this);
    }
}
