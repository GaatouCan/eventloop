#pragma once

#include "PipelineContext.h"

#include <memory>

namespace uranus::pipeline {
    using std::unique_ptr;

    template<PipelineHandlerType T>
    class Pipeline;

    template<PipelineHandlerType T>
    class DefaultPipelineContext : public virtual PipelineContext<T> {

    public:
        using HandlerType = T;

        DefaultPipelineContext(Pipeline<T> *pipeline, size_t index, T *handler);
        ~DefaultPipelineContext() override;

        [[nodiscard]] T *GetHandler() const override { return handler_.get(); }

        [[nodiscard]] int GetInboundMask() const override { return inbound_mask_; }
        [[nodiscard]] int GetOutboundMask() const override { return outbound_mask_; }

    private:
        Pipeline<T> *const pipeline_;

        const size_t index_;

        const int inbound_mask_;
        const int outbound_mask_;

        unique_ptr<T> handler_;
    };

    template<PipelineHandlerType T>
    DefaultPipelineContext<T>::DefaultPipelineContext(Pipeline<T> *pipeline, size_t index, T *handler)
        : pipeline_(pipeline),
          index_(index),
          inbound_mask_(handler->GetInboundMask()),
          outbound_mask_(handler->GetOutboundMask()),
          handler_(handler) {
    }

    template<PipelineHandlerType T>
    DefaultPipelineContext<T>::~DefaultPipelineContext() {

    }
}
