#pragma once

#include "AbstractHandlerContext.h"

#include <memory>
#include <string>

namespace uranus::pipeline {

    using std::unique_ptr;
    using std::string;

    template<PipelineContextType Ctx>
    class DefaultFixedPipeline;

    template<PipelineHandlerType T>
    class DefaultFixedHandlerContext : public AbstractHandlerContext<T> {

        template<PipelineContextType Ctx>
        friend class DefaultFixedPipeline;

    public:
        using HandlerType = kClearType<T>;

        DefaultFixedHandlerContext(AbstractPipeline<HandlerType> *pipeline, size_t index, string name, HandlerType *handle);
        ~DefaultFixedHandlerContext() override;

        DefaultFixedHandlerContext(DefaultFixedHandlerContext &&rhs) noexcept;
        DefaultFixedHandlerContext &operator=(DefaultFixedHandlerContext &&rhs) noexcept;

        [[nodiscard]] HandlerType *GetHandler() const override;

    private:
        size_t index_;
        string name;

        int inbound_mask_;
        int outbound_mask_;

        unique_ptr<T> handler_;
    };

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::DefaultFixedHandlerContext(
        AbstractPipeline<HandlerType> *pipeline,
        const size_t index,
        string name,
        HandlerType *handle
    ) : AbstractHandlerContext<T>(pipeline),
        index_(index),
        name(std::move(name)),
        handler_(handle) {
        inbound_mask_ = handler_->GetInboundMask();
        outbound_mask_ = handler_->GetOutboundMask();
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::~DefaultFixedHandlerContext() = default;

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::DefaultFixedHandlerContext(DefaultFixedHandlerContext &&rhs) noexcept
        : AbstractHandlerContext<T>(std::move(rhs)),
          index_(rhs.index_),
          name(std::move(rhs.name)),
          inbound_mask_(rhs.inbound_mask_),
          outbound_mask_(rhs.outbound_mask_),
          handler_(std::move(rhs.handler_)) {
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T> &DefaultFixedHandlerContext<T>::operator=(DefaultFixedHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            index_ = rhs.index_;
            name = std::move(rhs.name);
            inbound_mask_ = rhs.inbound_mask_;
            outbound_mask_ = rhs.outbound_mask_;
            handler_ = std::move(rhs.handler_);
        }

        return *this;
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::HandlerType *DefaultFixedHandlerContext<T>::GetHandler() const {
        return handler_.get();
    }
}
