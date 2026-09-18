#pragma once

#include "PipelineContext.h"

#include <memory>
#include <string>

namespace uranus::pipeline {

    using std::unique_ptr;

    template<PipelineHandlerType T, PipelineContextType<T> C>
    class FixedVectorPipeline;


    template<PipelineHandlerType T, PipelineContextType<T> Derived>
    class FixedVectorPipelineContext : public virtual PipelineContext<T> {

        template<PipelineHandlerType U, PipelineContextType<T> C>
        friend class FixedVectorPipeline;

    public:
        using HandlerType = kClearType<T>;
        using PipelineType = FixedVectorPipeline<HandlerType, Derived>;

        FixedVectorPipelineContext(PipelineType *pipeline, size_t index, std::string name, HandlerType *handler);
        ~FixedVectorPipelineContext() override;

    protected:
        FixedVectorPipelineContext *FindNextInboundHandler();
        FixedVectorPipelineContext *FindPreviousOutboundHandler();

    private:
        PipelineType * const pipeline_;
        const size_t index_;

        int inbound_mask_;
        int outbound_mask_;
        std::string name_;
        unique_ptr<HandlerType> handler_;
    };
}
