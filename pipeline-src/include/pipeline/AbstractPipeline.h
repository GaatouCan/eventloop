#pragma once

#include "Pipeline.h"
#include "PippelineHandler.h"

namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class AbstractPipeline : public Pipeline {

    public:
        virtual AbstractPipeline &AddFirst(T *) = 0;
        virtual AbstractPipeline &AddLast(T *) = 0;

        virtual AbstractPipeline &RemoveFirst(T *) = 0;
        virtual AbstractPipeline &RemoveLast(T *) = 0;
    };
}
