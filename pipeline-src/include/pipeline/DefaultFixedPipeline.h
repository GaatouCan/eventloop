#pragma once

#include "AbstractPipeline.h"
#include "DefaultFixedPipelineHandlerContext.h"

#include <algorithm>
#include <iterator>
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
        AbstractPipelineHandlerContext<HandlerType> *FindNextInboundContext(int mask, const AbstractPipelineHandlerContext<HandlerType> *cur) override;
        AbstractPipelineHandlerContext<HandlerType> *FindPreviousOutboundContext(int mask, const AbstractPipelineHandlerContext<HandlerType> *cur) override;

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

        ContextType ctx(this, 0, "", handler);
        auto it = list_.insert(list_.begin(), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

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
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        auto it = std::find_if(list_.begin(), list_.end(), [handler](const ContextType &ctx) {
            return ctx.handler_.get() == handler;
        });

        if (it != list_.end()) {
            for (it = list_.erase(it); it != list_.end(); ++it) {
                --it->index_;
            }
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::RemoveLast(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        auto it = std::find_if(list_.rbegin(), list_.rend(), [handler](const ContextType &ctx) {
            return ctx.handler_.get() == handler;
        });

        if (it != list_.rend()) {
            for (auto next = list_.erase(std::prev(it.base())); next != list_.end(); ++next) {
                --next->index_;
            }
        }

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

        auto it = std::find_if(list_.begin(), list_.end(), [&name](const ContextType &ctx) {
            return ctx.name == name;
        });

        if (it == list_.end()) {
            this->AddFirst(handler);
            return *this;
        }

        ContextType ctx(this, it->index_, "", handler);
        it = list_.insert(it, std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::AddAfter(
        const string &name,
        HandlerType *handler
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Handler is nullptr");
        }

        if (name.empty()) {
            this->AddLast(handler);
            return *this;
        }

        auto it = std::find_if(list_.begin(), list_.end(), [&name](const ContextType &ctx) {
            return ctx.name == name;
        });

        if (it == list_.end()) {
            this->AddLast(handler);
            return *this;
        }

        ContextType ctx(this, it->index_ + 1, "", handler);
        it = list_.insert(std::next(it), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::Remove(const string &name) {
        if (name.empty())
            return *this;

        auto it = std::find_if(list_.begin(), list_.end(), [&name](const ContextType &ctx) {
            return ctx.name == name;
        });
        if (it != list_.end()) {
            for (it = list_.erase(it); it != list_.end(); ++it) {
                --it->index_;
            }
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::FindNextInboundContext(
        const int mask,
        const AbstractPipelineHandlerContext<HandlerType> *cur
    ) {
        const auto *temp = dynamic_cast<const ContextType *>(cur);
        if (temp == nullptr) {
            return nullptr;
        }

        size_t index = temp->index_ + 1;
        while (index < list_.size()) {
            auto &ctx = list_[index++];

            if ((ctx.inbound_mask_ & mask) != 0) {
                return &ctx;
            }
        }

        return nullptr;
    }

    template<PipelineContextType Ctx>
    AbstractPipelineHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::FindPreviousOutboundContext(
        const int mask,
        const AbstractPipelineHandlerContext<HandlerType> *cur
    ) {
        const auto *temp = dynamic_cast<const ContextType *>(cur);
        if (temp == nullptr) {
            return nullptr;
        }

        size_t index = temp->index_;
        while (index > 0) {
            auto &ctx = list_[--index];

            if ((ctx.outbound_mask_ & mask) != 0) {
                return &ctx;
            }
        }

        return nullptr;
    }
}
