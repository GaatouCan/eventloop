#pragma once

#include "pipeline/Pipeline.h"
#include "pipeline/AbstractHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline : public virtual Pipeline<T> {

        template<PipelineHandlerType>
        friend class AbstractHandlerContext;

    public:
        using HandlerType = kClearType<T>;
        using ContextType = AbstractHandlerContext<T>;

    protected:
        virtual ContextType *findNextInboundContext(int mask, const ContextType *cur) = 0;
        virtual ContextType *findPreviousOutboundContext(int mask, const ContextType *cur) = 0;
    };
}

#include "pipeline/internal/AbstractHandlerContext.inl" // IWYU pragma: keep
