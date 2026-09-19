#pragma once

#include "Pipeline.h"
#include "AbstractPipelineHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline : public virtual Pipeline<T> {

        template<PipelineHandlerType U>
        friend class AbstractPipelineHandlerContext;

    public:
        using HandlerType = kClearType<T>;
        using ContextType = AbstractPipelineHandlerContext<T>;

    protected:
        virtual ContextType *FindNextInboundContext(int mask, const ContextType *cur) = 0;
        virtual ContextType *FindPreviousOutboundContext(int mask, const ContextType *cur) = 0;
    };
}

#include "internal/AbstractPipelineHandlerContext.inl"
