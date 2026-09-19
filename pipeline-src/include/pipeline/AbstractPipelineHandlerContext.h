#pragma once

#include "PipelineHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline;

    template<PipelineHandlerType T>
    class AbstractPipelineHandlerContext : public virtual PipelineHandlerContext<T> {

        template<PipelineHandlerType U>
        friend class AbstractPipeline;

    public:
        explicit AbstractPipelineHandlerContext(AbstractPipeline<T> *pipeline);
        ~AbstractPipelineHandlerContext() override;

        [[nodiscard]] Pipeline<T> *GetPipeline() const override;

    protected:
        AbstractPipelineHandlerContext<T> *FindNextPipelineContext();
        AbstractPipelineHandlerContext<T> *FindPreviousOutboundContext();

    protected:
        AbstractPipeline<T> *const pipeline_;
    };
}
