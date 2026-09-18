#pragma once

#include "Pipeline.h"
#include "FixedVectorPipelineContext.h"

#include <vector>
#include <memory>
#include <stdexcept>


namespace uranus::pipeline {
    using std::vector;
    using std::unique_ptr;

    template<PipelineHandlerType T, PipelineContextType<T> C>
    class FixedVectorPipeline : public virtual Pipeline<T> {
    public:
        using HandlerType = kClearType<T>;
        using ContextType = kClearType<C>;

        Pipeline<HandlerType> &AddFirst(HandlerType *) override;
        Pipeline<HandlerType> &AddLast(HandlerType *) override;

        Pipeline<HandlerType> &RemoveFirst(HandlerType *) override;
        Pipeline<HandlerType> &RemoveLast(HandlerType *) override;

        Pipeline<HandlerType> &AddBefore(const std::string &name, HandlerType *) override;
        Pipeline<HandlerType> &AddAfter(const std::string &name, HandlerType *) override;

        Pipeline<HandlerType> &Remove(const std::string &name) override;

    private:
        std::vector<ContextType> list_;
    };
}

#include "internal/FixedVectorPipelineContext.inl"

namespace uranus::pipeline {
    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::AddFirst(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Pipeline handler is null");
        }

        ContextType ctx(this, list_.size(), "", handler);
        list_.emplace_back(std::move(ctx));

        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::AddLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::RemoveFirst(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::RemoveLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::AddBefore(
        const std::string &name,
        HandlerType *handler
    ) {
        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::AddAfter(
        const std::string &name,
        HandlerType *handler
    ) {
        return *this;
    }

    template<PipelineHandlerType T, PipelineContextType<T> C>
    Pipeline<typename FixedVectorPipeline<T, C>::HandlerType> &FixedVectorPipeline<T, C>::Remove(
        const std::string &name
    ) {
        return *this;
    }
}
