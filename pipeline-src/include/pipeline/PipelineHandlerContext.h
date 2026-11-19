#pragma once

#include "pipeline/PipelineHandler.h"


namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class Pipeline;

    template<PipelineHandlerType T>
    class PipelineHandlerContext {

    public:
        using HandlerType = kClearType<T>;

        PipelineHandlerContext() = default;
        virtual ~PipelineHandlerContext() = default;

        [[nodiscard]] virtual Pipeline<HandlerType> *pipeline() const = 0;
        [[nodiscard]] virtual HandlerType *handler() const = 0;
    };

    template<class T>
    concept PipelineContextType = std::derived_from<T, PipelineHandlerContext<typename T::HandlerType>>;
}
