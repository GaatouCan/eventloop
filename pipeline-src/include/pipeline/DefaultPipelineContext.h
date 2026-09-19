#pragma once

#include "AbstractPipelineContext.h"

#include <memory>
#include <string>

namespace uranus::pipeline {

    using std::unique_ptr;
    using std::string;

    template<PipelineContextType Ctx>
    class DefaultFixedPipeline;

    template<PipelineHandlerType T>
    class DefaultPipelineContext : public AbstractPipelineContext<T> {

        template<PipelineContextType Ctx>
        friend class DefaultFixedPipeline;

    public:
        using HandlerType = kClearType<T>;

        DefaultPipelineContext(AbstractPipeline<HandlerType> *pipeline, size_t index, string name, HandlerType *handle);
        ~DefaultPipelineContext() override;

    private:
        size_t index_;
        string name;

        int inbound_mask_;
        int outbound_mask_;

        unique_ptr<T> handler_;
    };

    template<PipelineHandlerType T>
    DefaultPipelineContext<T>::DefaultPipelineContext(
        AbstractPipeline<HandlerType> *pipeline,
        const size_t index,
        string name,
        HandlerType *handle
    ) : AbstractPipelineContext<T>(pipeline),
        index_(index),
        name(std::move(name)),
        handler_(handle) {
        inbound_mask_ = handler_->GetInboundMask();
        outbound_mask_ = handler_->GetOutboundMask();
    }

    template<PipelineHandlerType T>
    DefaultPipelineContext<T>::~DefaultPipelineContext() {
    }
}
