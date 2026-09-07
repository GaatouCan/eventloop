#pragma once

#include "common/common.export.h"
#include "common/noncopy.h"

namespace uranus {

    class COMMON_API PipelineHandler {

    public:
        PipelineHandler();
        virtual ~PipelineHandler();

        DISABLE_COPY_MOVE(PipelineHandler)

        [[nodiscard]] virtual int GetMask() const = 0;
    };

}
