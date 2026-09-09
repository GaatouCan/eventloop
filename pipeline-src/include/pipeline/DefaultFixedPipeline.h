#pragma once

#include "Pipeline.h"
#include "DefaultPipelineContext.h"

#include <vector>

namespace uranus::pipeline {

    using std::vector;

    template<class Ctx>
    class DefaultFixedPipeline : public virtual Pipeline<typename Ctx::HandlerType> {

    public:
        using HandlerType = Ctx::HandlerType;
        using ContextType = Ctx;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &AddLast(HandlerType *handler) override;

    protected:
        // ContextType *FindNextInboundHandler(int mask, ContextType *cur);
        // ContextType *FindPreviousOutboundHandler(int mask, ContextType *cur);

    private:
        vector<Ctx> handlers_;
    };

    template<class Ctx>
    DefaultFixedPipeline<Ctx>::DefaultFixedPipeline() {
        static_assert(std::derived_from<Ctx, DefaultPipelineContext<HandlerType>>);
    }

    template<class Ctx>
    DefaultFixedPipeline<Ctx>::~DefaultFixedPipeline() = default;

    template<class Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddLast(HandlerType *handler) {
        if (handler == nullptr)
            return this;

        handlers_.emplace_back(this, handlers_.size(), handler);
        return this;
    }

    // template<class Ctx>
    // DefaultFixedPipeline<Ctx>::ContextType *DefaultFixedPipeline<Ctx>::FindNextInboundHandler(int mask, ContextType *cur) {
    //     size_t idx = cur == nullptr ? 0 : cur->index_;
    //     while (idx++ < handlers_.size()) {
    //         if (handlers_[idx].inbound_mask_ & mask)
    //             return &handlers_[idx];
    //     }
    //     return nullptr;
    // }
    //
    // template<class Ctx>
    // DefaultFixedPipeline<Ctx>::ContextType *DefaultFixedPipeline<Ctx>::FindPreviousOutboundHandler(int mask, ContextType *cur) {
    //     size_t idx = cur == nullptr ? handlers_.size() - 1 : cur->index_ - 1;
    //     do {
    //         if (handlers_[idx].outbound_mask_ & mask)
    //             return &handlers_[idx];
    //     } while (idx-- != 0);
    //     return nullptr;
    // }
}
