#pragma once

#include "common/common.export.h"
#include "common/noncopy.h"

namespace uranus {

    class Pipeline;

    class COMMON_API PipelineContext {

    public:
        PipelineContext();
        virtual ~PipelineContext();

        DISABLE_COPY_MOVE(PipelineContext)

        [[nodiscard]] virtual bool IsFire() const = 0;

        [[nodiscard]] virtual Pipeline *GetPipeline() const = 0;
    };

}
