#pragma once

#include "Pipeline.h"
#include "DefaultPipelineContext.h"

#include <vector>

namespace uranus::pipeline {

    using std::vector;

    template<class Ctx>
    class DefaultFixedPipeline : public virtual Pipeline<typename Ctx::HandlerType> {

    public:
        using HandlerType = typename Ctx::HandlerType;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &AddLast(HandlerType *handler) override;

    private:
        vector<Ctx> handlers_;
    };

    template<class Ctx>
    DefaultFixedPipeline<Ctx>::DefaultFixedPipeline() {
        static_assert(std::derived_from<Ctx, DefaultPipelineContext<HandlerType>>);
    }

    template<class Ctx>
    DefaultFixedPipeline<Ctx>::~DefaultFixedPipeline() {
    }

    template<class Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddLast(HandlerType *handler) {
        if (handler == nullptr)
            return this;

        handlers_.emplace_back(this, handler);
        return this;
    }
}
