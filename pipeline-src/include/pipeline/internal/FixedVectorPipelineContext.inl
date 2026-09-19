#pragma once

#include <utility>

#include "pipeline/FixedVectorPipelineContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T, class Derived>
    FixedVectorPipelineContext<T, Derived>::FixedVectorPipelineContext(
        PipelineType *pipeline,
        const size_t index,
        std::string name,
        HandlerType *handler
    ) : pipeline_(pipeline),
        index_(index),
        name_(std::move(name)),
        handler_(handler) {
        inbound_mask_ = handler_->GetInboundMask();
        outbound_mask_ = handler_->GetOutboundMask();
    }

    template<PipelineHandlerType T, class Derived>
    FixedVectorPipelineContext<T, Derived>::~FixedVectorPipelineContext() {
    }

    template<PipelineHandlerType T, class Derived>
    FixedVectorPipelineContext<T, Derived> *FixedVectorPipelineContext<T, Derived>::FindNextInboundHandler() {

    }

    template<PipelineHandlerType T, class Derived>
    FixedVectorPipelineContext<T, Derived> *FixedVectorPipelineContext<T, Derived>::FindPreviousOutboundHandler() {

    }
}
