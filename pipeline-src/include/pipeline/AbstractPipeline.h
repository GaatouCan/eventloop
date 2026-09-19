#pragma once

#include "Pipeline.h"
#include "AbstractHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline : public virtual Pipeline<T> {

        template<PipelineHandlerType U>
        friend class AbstractHandlerContext;

    public:
        using HandlerType = kClearType<T>;
        using ContextType = AbstractHandlerContext<T>;

    protected:
        virtual ContextType *FindNextInboundContext(int mask, const ContextType *cur) = 0;
        virtual ContextType *FindPreviousOutboundContext(int mask, const ContextType *cur) = 0;
    };
}

#include "internal/AbstractHandlerContext.inl"
