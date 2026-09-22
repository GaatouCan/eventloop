#pragma once

#include "PipelineHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline;

    template<PipelineHandlerType T>
    class AbstractHandlerContext : public virtual PipelineHandlerContext<T> {

        template<PipelineHandlerType U>
        friend class AbstractPipeline;

    public:
        explicit AbstractHandlerContext(AbstractPipeline<T> *pipeline);
        ~AbstractHandlerContext() override;

        [[nodiscard]] Pipeline<T> *GetPipeline() const override;

        AbstractHandlerContext(const AbstractHandlerContext &) = delete;
        AbstractHandlerContext &operator=(const AbstractHandlerContext &) = delete;

        AbstractHandlerContext(AbstractHandlerContext &&rhs) noexcept;
        AbstractHandlerContext &operator=(AbstractHandlerContext &&rhs) noexcept;

    protected:
        AbstractHandlerContext *FindNextPipelineContext(int mask);
        AbstractHandlerContext *FindPreviousOutboundContext(int mask);

    protected:
        AbstractPipeline<T> *const pipeline_;
    };
}
