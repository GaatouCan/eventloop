#pragma once

#include "PipelineContext.h"

#include <memory>

namespace uranus::pipeline {

    using std::unique_ptr;

    template<PipelineHandlerType T>
    class FixedVectorPipelineContext;

    template<class T>
    requires std::derived_from<T, FixedVectorPipelineContext<typename T::HandleType>>
    class FixedVectorPipeline;

    template<PipelineHandlerType T>
    class FixedVectorPipelineContext : public virtual PipelineContext<T> {

    public:
        using HandlerType = kClearType<T>;
    };
}
