#pragma once

#include "Pipeline.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class DefaultFixedPipeline : public virtual Pipeline<T> {

    };
}
