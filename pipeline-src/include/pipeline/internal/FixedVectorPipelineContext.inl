#pragma once

#include <utility>

#include "PipelineInboundHandler.h"
#include "PipelineOutboundHandler.h"
#include "pipeline/FixedVectorPipelineContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived>::FixedVectorPipelineContext(
        PipelineType *pipeline,
        const size_t index,
        std::string name,
        HandlerType *handler
    ) : pipeline_(pipeline),
        index_(index),
        name_(std::move(name)),
        handler_(handler) {

        if (const auto *temp = dynamic_cast<PipelineInboundHandler *>(handler_.get())) {
            inbound_mask_ = temp->GetInboundMask();
        }

        if (const auto *temp = dynamic_cast<PipelineOutboundHandler *>(handler_.get())) {
            outbound_mask_ = temp->GetOutboundMask();
        }
    }

    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived>::~FixedVectorPipelineContext() {
    }

    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived> *FixedVectorPipelineContext<T, Derived>::FindNextInboundHandler() {

    }

    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    FixedVectorPipelineContext<T, Derived> *FixedVectorPipelineContext<T, Derived>::FindPreviousOutboundHandler() {

    }
}
