#pragma once

#include "AbstractPipeline.h"
#include "DefaultPipelineContext.h"

namespace uranus::pipeline {
    template<PipelineHandlerType T, class Ctx>
    class DefaultPipeline : public AbstractPipeline<T> {
    public:
        using HandlerType = kClearType<T>;
        using ContextType = kClearType<Ctx>;

        DefaultPipeline();
        ~DefaultPipeline() override;

        Pipeline<T> &AddFirst(HandlerType *handler) override;
        Pipeline<T> &AddLast(HandlerType *handler) override;

        Pipeline<T> &RemoveFirst(HandlerType *) override;
        Pipeline<T> &RemoveLast(HandlerType *) override;

        Pipeline<T> &AddBefore(const std::string &name, HandlerType *handler) override;
        Pipeline<T> &AddAfter(const std::string &name, HandlerType *handler) override;

        Pipeline<T> &Remove(const std::string &name) override;

        AbstractPipelineContext<T> *FindNextInboundContext(const AbstractPipelineContext<T> *cur) override;
        AbstractPipelineContext<T> *FindPreviousOutboundContext(const AbstractPipelineContext<T> *cur) override;
    };

    template<PipelineHandlerType T, class Ctx>
    DefaultPipeline<T, Ctx>::DefaultPipeline() {
        static_assert(std::derived_from<Ctx, DefaultPipelineContext<T> >);
    }

    template<PipelineHandlerType T, class Ctx>
    DefaultPipeline<T, Ctx>::~DefaultPipeline() {
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::AddFirst(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::AddLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::RemoveFirst(HandlerType *) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::RemoveLast(HandlerType *) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::AddBefore(const std::string &name, HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::AddAfter(const std::string &name, HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    Pipeline<T> &DefaultPipeline<T, Ctx>::Remove(const std::string &name) {
        return *this;
    }

    template<PipelineHandlerType T, class Ctx>
    AbstractPipelineContext<T> *DefaultPipeline<T, Ctx>::FindNextInboundContext(
        const AbstractPipelineContext<T> *cur
    ) {
        return nullptr;
    }

    template<PipelineHandlerType T, class Ctx>
    AbstractPipelineContext<T> *DefaultPipeline<T, Ctx>::FindPreviousOutboundContext(
        const AbstractPipelineContext<T> *cur
    ) {
        return nullptr;
    }
}
