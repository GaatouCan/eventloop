#pragma once

#include "pipeline.export.h"

#include <common/noncopy.h>


namespace uranus::pipeline {

    class PIPELINE_API Pipeline {

    public:
        Pipeline();
        virtual ~Pipeline();

        DISABLE_COPY_MOVE(Pipeline)
    };

}
