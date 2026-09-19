#pragma once

#include "pipeline.export.h"

#include <common/noncopy.h>
#include <concepts>


namespace uranus::pipeline {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class PIPELINE_API PipelineHandler {

    public:
        PipelineHandler();
        virtual ~PipelineHandler();

        DISABLE_COPY_MOVE(PipelineHandler)

        [[nodiscard]] virtual int GetInboundMask() const { return 0; }
        [[nodiscard]] virtual int GetOutboundMask() const { return 0; }
    };

    template<class T>
    concept PipelineHandlerType = std::derived_from<T, PipelineHandler>;
}
