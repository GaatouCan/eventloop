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

        DISABLE_COPY(AbstractPipelineHandlerContext)

        AbstractPipelineHandlerContext(AbstractPipelineHandlerContext &&rhs) noexcept;
        AbstractPipelineHandlerContext &operator=(AbstractPipelineHandlerContext &&rhs) noexcept;

    protected:
        AbstractPipelineHandlerContext *FindNextPipelineContext(int mask);
        AbstractPipelineHandlerContext *FindPreviousOutboundContext(int mask);

    protected:
        AbstractPipeline<T> *const pipeline_;
    };
}
