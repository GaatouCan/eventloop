#pragma once

#include "AbstractPipeline.h"
#include "DefaultFixedPipelineHandlerContext.h"

#include <vector>
#include <exception>
#include <stdexcept>

namespace uranus::pipeline {

    using std::vector;

    template<PipelineContextType T>
    class DefaultFixedPipeline : public AbstractPipeline<typename T::HandlerType> {

    public:
        using ContextType = kClearType<T>;
        using HandlerType = ContextType::HandlerType;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &AddFirst(HandlerType *handler) override;
        Pipeline<HandlerType> &AddLast(HandlerType *handler) override;

        Pipeline<HandlerType> &RemoveFirst(HandlerType *) override;
        Pipeline<HandlerType> &RemoveLast(HandlerType *) override;

        Pipeline<HandlerType> &AddBefore(const string &name, HandlerType *handler) override;
        Pipeline<HandlerType> &AddAfter(const string &name, HandlerType *handler) override;

        Pipeline<HandlerType> &Remove(const string &name) override;

    protected:
        AbstractPipelineHandlerContext<HandlerType> *FindNextInboundContext(const AbstractPipelineHandlerContext<HandlerType> *cur) override;
        AbstractPipelineHandlerContext<HandlerType> *FindPreviousOutboundContext(const AbstractPipelineHandlerContext<HandlerType> *cur) override;

    private:
        vector<ContextType> list_;
    };

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::DefaultFixedPipeline() {
        static_assert(std::derived_from<Ctx, DefaultFixedPipelineHandlerContext<HandlerType>>);
    }

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::~DefaultFixedPipeline() {
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddFirst(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        ContextType ctx(this, list_.size(), "", handler);
        list_.insert(list_.begin(), std::move(ctx));

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddLast(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        ContextType ctx(this, list_.size(), "", handler);
        list_.push_back(std::move(ctx));

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::RemoveFirst(HandlerType *handler) {

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::RemoveLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddBefore(
        const string &name,
        HandlerType *handler
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        if (name.empty()) {
            this->AddFirst(handler);
            return *this;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddAfter(
        const string &name,
        HandlerType *handler
    ) {
        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::Remove(const string &name) {
        return *this;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::FindNextInboundContext(
        const AbstractPipelineHandlerContext<HandlerType> *cur
    ) {
        return nullptr;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::FindPreviousOutboundContext(
        const AbstractPipelineHandlerContext<HandlerType> *cur
    ) {
        return nullptr;
    }
}
