#pragma once

#include "AbstractPipelineHandlerContext.h"

#include <memory>
#include <string>

namespace uranus::pipeline {

    using std::unique_ptr;
    using std::string;

    template<PipelineContextType Ctx>
    class DefaultFixedPipeline;

    template<PipelineHandlerType T>
    class DefaultPipelineHandlerContext : public AbstractPipelineHandlerContext<T> {

        template<PipelineContextType Ctx>
        friend class DefaultFixedPipeline;

    public:
        using HandlerType = kClearType<T>;

        DefaultPipelineHandlerContext(AbstractPipeline<HandlerType> *pipeline, size_t index, string name, HandlerType *handle);
        ~DefaultPipelineHandlerContext() override;

        DefaultPipelineHandlerContext(DefaultPipelineHandlerContext &&rhs) noexcept;
        DefaultPipelineHandlerContext &operator=(DefaultPipelineHandlerContext &&rhs) noexcept;

    private:
        size_t index_;
        string name;

        int inbound_mask_;
        int outbound_mask_;

        unique_ptr<T> handler_;
    };

    template<PipelineHandlerType T>
    DefaultPipelineHandlerContext<T>::DefaultPipelineHandlerContext(
        AbstractPipeline<HandlerType> *pipeline,
        const size_t index,
        string name,
        HandlerType *handle
    ) : AbstractPipelineHandlerContext<T>(pipeline),
        index_(index),
        name(std::move(name)),
        handler_(handle) {
        inbound_mask_ = handler_->GetInboundMask();
        outbound_mask_ = handler_->GetOutboundMask();
    }

    template<PipelineHandlerType T>
    DefaultPipelineHandlerContext<T>::~DefaultPipelineHandlerContext() {
    }

    template<PipelineHandlerType T>
    DefaultPipelineHandlerContext<T>::DefaultPipelineHandlerContext(DefaultPipelineHandlerContext &&rhs) noexcept
        : AbstractPipelineHandlerContext<T>(std::move(rhs)),
          index_(rhs.index_),
          name(std::move(rhs.name)),
          inbound_mask_(rhs.inbound_mask_),
          outbound_mask_(rhs.outbound_mask_),
          handler_(std::move(rhs.handler_)) {
    }

    template<PipelineHandlerType T>
    DefaultPipelineHandlerContext<T> &DefaultPipelineHandlerContext<T>::operator=(DefaultPipelineHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            index_ = rhs.index_;
            name = std::move(rhs.name);
            inbound_mask_ = rhs.inbound_mask_;
            outbound_mask_ = rhs.outbound_mask_;
            handler_ = std::move(rhs.handler_);
        }

        return *this;
    }
}
