#pragma once

#include "pipeline/AbstractHandlerContext.h"

#include <functional>
#include <memory>
#include <string>


namespace uranus::pipeline {

    using std::unique_ptr;
    using std::string;
    using std::function;

    template<PipelineContextType Ctx>
    class DefaultFixedPipeline;

    template<PipelineHandlerType T>
    class DefaultFixedHandlerContext : public AbstractHandlerContext<T> {

        template<PipelineContextType>
        friend class DefaultFixedPipeline;

    public:
        using HandlerType = kClearType<T>;
        using HandlerDeleter = function<void(HandlerType *)>;

        DefaultFixedHandlerContext(AbstractPipeline<HandlerType> *pipeline, size_t index, string name, HandlerType *handle, HandlerDeleter del);
        ~DefaultFixedHandlerContext() override;

        DefaultFixedHandlerContext(DefaultFixedHandlerContext &&rhs) noexcept;
        DefaultFixedHandlerContext &operator=(DefaultFixedHandlerContext &&rhs) noexcept;

        [[nodiscard]] HandlerType *handler() const override;

    private:
        size_t index_;
        string name_;

        int inboundMask_;
        int outboundMask_;

        unique_ptr<T, HandlerDeleter> handler_;
    };

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::DefaultFixedHandlerContext(
        AbstractPipeline<HandlerType> *pipeline,
        const size_t index,
        string name,
        HandlerType *handle,
        HandlerDeleter del
    ) : AbstractHandlerContext<T>(pipeline),
        index_(index),
        name_(std::move(name)),
        handler_(handle, std::move(del)) {
        inboundMask_ = handler_->getInboundMask();
        outboundMask_ = handler_->getOutboundMask();
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::~DefaultFixedHandlerContext() = default;

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::DefaultFixedHandlerContext(DefaultFixedHandlerContext &&rhs) noexcept
        : AbstractHandlerContext<T>(std::move(rhs)),
          index_(rhs.index_),
          name_(std::move(rhs.name_)),
          inboundMask_(rhs.inboundMask_),
          outboundMask_(rhs.outboundMask_),
          handler_(std::move(rhs.handler_)) {
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T> &DefaultFixedHandlerContext<T>::operator=(DefaultFixedHandlerContext &&rhs) noexcept {
        if (this != &rhs) {
            index_ = rhs.index_;
            name_ = std::move(rhs.name_);
            inboundMask_ = rhs.inboundMask_;
            outboundMask_ = rhs.outboundMask_;
            handler_ = std::move(rhs.handler_);
        }

        return *this;
    }

    template<PipelineHandlerType T>
    DefaultFixedHandlerContext<T>::HandlerType *DefaultFixedHandlerContext<T>::handler() const {
        return handler_.get();
    }
}
