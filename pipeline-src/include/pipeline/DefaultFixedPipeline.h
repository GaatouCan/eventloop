#pragma once

#include "AbstractPipeline.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class DefaultFixedPipeline : public virtual AbstractPipeline<T> {

    };
}
