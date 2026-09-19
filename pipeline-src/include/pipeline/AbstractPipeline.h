#pragma once

#include "Pipeline.h"
#include "AbstractPipelineContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline : public virtual Pipeline<T> {

        template<PipelineHandlerType U>
        friend class AbstractPipelineContext;

    public:
        using HandlerType = kClearType<T>;
        using ContextType = AbstractPipelineContext<T>;

    protected:
        virtual ContextType *FindNextInboundContext(const ContextType *cur) = 0;
        virtual ContextType *FindPreviousOutboundContext(const ContextType *cur) = 0;
    };
}

#include "internal/AbstractPipelineContext.inl"
