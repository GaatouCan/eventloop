#pragma once

#include "AbstractPipeline.h"
#include "DefaultPipelineContext.h"

#include <vector>

namespace uranus::pipeline {

    using std::vector;

    template<PipelineContextType T>
    class DefaultFixedPipeline : public AbstractPipeline<typename T::HandlerType> {

    public:
        using ContextType = kClearType<T>;
        using HandlerType = typename ContextType::HandlerType;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &AddFirst(HandlerType *handler) override;
        Pipeline<HandlerType> &AddLast(HandlerType *handler) override;

        Pipeline<HandlerType> &RemoveFirst(HandlerType *) override;
        Pipeline<HandlerType> &RemoveLast(HandlerType *) override;

        Pipeline<HandlerType> &AddBefore(const std::string &name, HandlerType *handler) override;
        Pipeline<HandlerType> &AddAfter(const std::string &name, HandlerType *handler) override;

        Pipeline<HandlerType> &Remove(const std::string &name) override;

    protected:
        AbstractPipelineContext<HandlerType> *FindNextInboundContext(const AbstractPipelineContext<HandlerType> *cur) override;
        AbstractPipelineContext<HandlerType> *FindPreviousOutboundContext(const AbstractPipelineContext<HandlerType> *cur) override;

    private:
        vector<ContextType> list_;
    };

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::DefaultFixedPipeline() {
        static_assert(std::derived_from<Ctx, DefaultPipelineContext<HandlerType>>);
    }

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::~DefaultFixedPipeline() {
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddFirst(HandlerType *handler) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::RemoveFirst(HandlerType *) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::RemoveLast(HandlerType *) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddBefore(
        const std::string &name, HandlerType *handler) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddAfter(
        const std::string &name, HandlerType *handler) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::Remove(
        const std::string &name) {
        return *this;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::
    FindNextInboundContext(const AbstractPipelineContext<HandlerType> *cur) {
        return nullptr;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::
    FindPreviousOutboundContext(const AbstractPipelineContext<HandlerType> *cur) {
        return nullptr;
    }
}
