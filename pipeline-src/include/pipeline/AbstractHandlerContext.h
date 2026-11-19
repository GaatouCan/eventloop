#pragma once

#include "pipeline/PipelineHandlerContext.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline;

    template<PipelineHandlerType T>
    class AbstractHandlerContext : public virtual PipelineHandlerContext<T> {

        template<PipelineHandlerType>
        friend class AbstractPipeline;

    public:
        explicit AbstractHandlerContext(AbstractPipeline<T> *pipeline);
        ~AbstractHandlerContext() override;

        [[nodiscard]] Pipeline<T> *pipeline() const override;

        AbstractHandlerContext(const AbstractHandlerContext &) = delete;
        AbstractHandlerContext &operator=(const AbstractHandlerContext &) = delete;

        AbstractHandlerContext(AbstractHandlerContext &&rhs) noexcept;
        AbstractHandlerContext &operator=(AbstractHandlerContext &&rhs) noexcept;

    protected:
        AbstractHandlerContext *findNextInboundContext(int mask);
        AbstractHandlerContext *findPreviousOutboundContext(int mask);

    protected:
        AbstractPipeline<T> *const pipeline_;
    };
}
