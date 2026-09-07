#pragma once

#include "common/common.export.h"
#include "common/noncopy.h"

namespace uranus {

    class PipelineHandler;
    class PipelineContext;

    class COMMON_API Pipeline {

    public:
        Pipeline();
        virtual ~Pipeline();

        DISABLE_COPY_MOVE(Pipeline)
    };

}