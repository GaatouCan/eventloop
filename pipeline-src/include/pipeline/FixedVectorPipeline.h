#pragma once

#include "Pipeline.h"
#include "FixedVectorPipelineContext.h"

#include <vector>
#include <memory>
#include <stdexcept>


namespace uranus::pipeline {
    using std::vector;
    using std::unique_ptr;

    template<PipelineHandlerType T, class C>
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

}
