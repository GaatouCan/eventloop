#pragma once

#include "PippelineHandler.h"

#include <common/noncopy.h>


namespace uranus::pipeline {


    template<PipelineHandlerType T>
    class Pipeline {

    public:
        Pipeline() = default;
        virtual ~Pipeline() = default;

        DISABLE_COPY_MOVE(Pipeline)

        virtual Pipeline &AddFirst(T *) = 0;
        virtual Pipeline &AddLast(T *) = 0;

        virtual Pipeline &RemoveFirst(T *) = 0;
        virtual Pipeline &RemoveLast(T *) = 0;
    };

}
