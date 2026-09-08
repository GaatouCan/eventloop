#pragma once

#include "pipeline.export.h"

#include <common/noncopy.h>
#include <concepts>

namespace uranus::pipeline {

    class PIPELINE_API PipelineHandler {

    public:
        PipelineHandler();
        virtual ~PipelineHandler();

        DISABLE_COPY_MOVE(PipelineHandler)

        [[nodiscard]] virtual int GetMask() const = 0;
    };

    template<class T>
    concept PipelineHandlerType = std::derived_from<T, PipelineHandler>;
}
