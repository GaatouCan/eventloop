#pragma once

#include "PipelineContext.h"

#include <memory>

namespace uranus::pipeline {

    using std::unique_ptr;


    template<PipelineHandlerType T>
    class FixedVectorPipelineContext : public virtual PipelineContext<T> {

    public:
        using HandlerType = kClearType<T>;
    };
}
