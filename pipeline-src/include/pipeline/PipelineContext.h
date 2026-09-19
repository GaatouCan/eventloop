#pragma once

#include "PipelineHandler.h"


namespace uranus::pipeline {

    template<PipelineHandlerType T>
    class Pipeline;

    template<PipelineHandlerType T>
    class PipelineContext {

    public:
        using HandlerType = kClearType<T>;

        PipelineContext() = default;
        virtual ~PipelineContext() = default;

        [[nodiscard]] virtual Pipeline<HandlerType> *GetPipeline() const = 0;
    };

    template<class T>
    concept PipelineContextType = std::derived_from<T, PipelineContext<typename T::HandlerType>>;
}
