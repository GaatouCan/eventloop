#pragma once

#include "PipelineContext.h"

#include <memory>

namespace uranus::pipeline {

    using std::unique_ptr;

    template<PipelineHandlerType T>
    class Pipeline;

    template<PipelineHandlerType T>
    class DefaultPipelineContext : public virtual PipelineContext<T> {

    public:
        DefaultPipelineContext(Pipeline<T> *pipeline, T *handler);
        ~DefaultPipelineContext() override;

    private:
        Pipeline<T> * const pipeline_;

        int mask_;
        unique_ptr<T> handler_;
    };
}
