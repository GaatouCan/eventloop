#pragma once

#include "PipelineContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline;

    template<PipelineHandlerType T>
    class AbstractPipelineContext : public virtual PipelineContext<T> {

        template<PipelineHandlerType U>
        friend class AbstractPipeline;

    public:
        explicit AbstractPipelineContext(AbstractPipeline<T> *pipeline);
        ~AbstractPipelineContext() override;

        [[nodiscard]] Pipeline<T> *GetPipeline() const override { return pipeline_; }

    protected:
        AbstractPipelineContext<T> *FindNextPipelineContext();
        AbstractPipelineContext<T> *FindPreviousOutboundContext();

    protected:
        AbstractPipeline<T> *const pipeline_;
    };
}
