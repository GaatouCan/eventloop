#pragma once

#include "pipeline/AbstractPipeline.h"
#include "pipeline/DefaultFixedHandlerContext.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <vector>


namespace uranus::pipeline {

    using std::vector;

    template<PipelineContextType T>
    class DefaultFixedPipeline : public AbstractPipeline<typename T::HandlerType> {

    public:
        using ContextType = kClearType<T>;
        using HandlerType = ContextType::HandlerType;
        using HandlerDeleter = typename Pipeline<HandlerType>::HandlerDeleter;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &pushFront(HandlerType *handler, HandlerDeleter del = nullptr) override;
        Pipeline<HandlerType> &pushBack(HandlerType *handler, HandlerDeleter del = nullptr) override;

        Pipeline<HandlerType> &pushFront(const string &name, HandlerType *handler, HandlerDeleter del = nullptr) override;
        Pipeline<HandlerType> &pushBack(const string &name, HandlerType *handler, HandlerDeleter del = nullptr) override;

        Pipeline<HandlerType> &removeFirst(HandlerType *) override;
        Pipeline<HandlerType> &removeLast(HandlerType *) override;

        Pipeline<HandlerType> &insertBefore(const string &target, HandlerType *handler, HandlerDeleter del = nullptr) override;
        Pipeline<HandlerType> &insertAfter(const string &target, HandlerType *handler, HandlerDeleter del = nullptr) override;

        Pipeline<HandlerType> &insertBefore(const string &target, const string &name, HandlerType *handler, HandlerDeleter del = nullptr) override;
        Pipeline<HandlerType> &insertAfter(const string &target, const string &name, HandlerType *handler, HandlerDeleter del = nullptr) override;

        Pipeline<HandlerType> &remove(const string &name) override;

    protected:
        AbstractHandlerContext<HandlerType> *findNextInboundContext(int mask, const AbstractHandlerContext<HandlerType> *cur) override;
        AbstractHandlerContext<HandlerType> *findPreviousOutboundContext(int mask, const AbstractHandlerContext<HandlerType> *cur) override;

    private:
        vector<ContextType> list_;
    };

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::DefaultFixedPipeline() {
        static_assert(std::derived_from<Ctx, DefaultFixedHandlerContext<HandlerType>>);
    }

    template<PipelineContextType Ctx>
    DefaultFixedPipeline<Ctx>::~DefaultFixedPipeline() {
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::pushFront(HandlerType *handler, HandlerDeleter del) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        ContextType ctx(this, 0, "", handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        auto it = list_.insert(list_.begin(), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::pushBack(HandlerType *handler, HandlerDeleter del) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        ContextType ctx(this, list_.size(), "", handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        list_.push_back(std::move(ctx));

        return *this;
    }

    template<PipelineContextType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> & DefaultFixedPipeline<T>::pushFront(
        const string &name,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        ContextType ctx(this, 0, name, handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        auto it = list_.insert(list_.begin(), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> & DefaultFixedPipeline<T>::pushBack(
        const string &name,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        ContextType ctx(this, list_.size(), name, handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        list_.push_back(std::move(ctx));

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::removeFirst(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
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
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::removeLast(HandlerType *handler) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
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
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::insertBefore(
        const string &target,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        if (target.empty()) {
            this->pushFront(handler, std::move(del));
            return *this;
        }

        auto it = std::find_if(list_.begin(), list_.end(), [&target](const ContextType &ctx) {
            return ctx.name_ == target;
        });

        if (it == list_.end()) {
            this->pushFront(handler, std::move(del));
            return *this;
        }

        ContextType ctx(this, it->index_, "", handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        it = list_.insert(it, std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::insertAfter(
        const string &target,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        if (target.empty()) {
            this->pushBack(handler, std::move(del));
            return *this;
        }

        auto it = std::find_if(list_.begin(), list_.end(), [&target](const ContextType &ctx) {
            return ctx.name_ == target;
        });

        if (it == list_.end()) {
            this->pushBack(handler, std::move(del));
            return *this;
        }

        ContextType ctx(this, it->index_ + 1, "", handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        it = list_.insert(std::next(it), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::insertBefore(
        const string &target,
        const string &name,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        if (target.empty()) {
            this->pushFront(name, handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
            return *this;
        }

        auto it = std::find_if(list_.begin(), list_.end(), [&target](const ContextType &ctx) {
            return ctx.name_ == target;
        });

        if (it == list_.end()) {
            this->pushFront(name, handler, std::move(del));
            return *this;
        }

        ContextType ctx(this, it->index_, name, handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        it = list_.insert(it, std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::insertAfter(
        const string &target,
        const string &name,
        HandlerType *handler,
        HandlerDeleter del
    ) {
        if (handler == nullptr) {
            throw std::invalid_argument("Default fixed pipeline handler is nullptr");
        }

        if (target.empty()) {
            this->pushBack(name, handler, std::move(del));
            return *this;
        }

        auto it = std::find_if(list_.begin(), list_.end(), [&target](const ContextType &ctx) {
            return ctx.name_ == target;
        });

        if (it == list_.end()) {
            this->pushBack(name, handler, std::move(del));
            return *this;
        }

        ContextType ctx(this, it->index_ + 1, name, handler, del != nullptr ? std::move(del) : std::default_delete<HandlerType>());
        it = list_.insert(std::next(it), std::move(ctx));
        for (++it; it != list_.end(); ++it) {
            ++it->index_;
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    Pipeline<typename DefaultFixedPipeline<Ctx>::HandlerType> &DefaultFixedPipeline<Ctx>::remove(const string &name) {
        if (name.empty())
            return *this;

        auto it = std::find_if(list_.begin(), list_.end(), [&name](const ContextType &ctx) {
            return ctx.name_ == name;
        });
        if (it != list_.end()) {
            for (it = list_.erase(it); it != list_.end(); ++it) {
                --it->index_;
            }
        }

        return *this;
    }

    template<PipelineContextType Ctx>
    AbstractHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::findNextInboundContext(
        const int mask,
        const AbstractHandlerContext<HandlerType> *cur
    ) {
        size_t index = 0;

        if (cur != nullptr) {
            const auto *temp = dynamic_cast<const ContextType *>(cur);
            if (temp == nullptr) {
                return nullptr;
            }
            index = temp->index_ + 1;
        }

        while (index < list_.size()) {
            auto &ctx = list_[index++];

            if ((ctx.inboundMask_ & mask) != 0) {
                return &ctx;
            }
        }

        return nullptr;
    }

    template<PipelineContextType Ctx>
    AbstractHandlerContext<typename DefaultFixedPipeline<Ctx>::HandlerType> *DefaultFixedPipeline<Ctx>::findPreviousOutboundContext(
        const int mask,
        const AbstractHandlerContext<HandlerType> *cur
    ) {
        size_t index = list_.size();

        if (cur != nullptr) {
            const auto *temp = dynamic_cast<const ContextType *>(cur);
            if (temp == nullptr) {
                return nullptr;
            }
            index = temp->index_;
        }

        while (index > 0) {
            auto &ctx = list_[--index];

            if ((ctx.outboundMask_ & mask) != 0) {
                return &ctx;
            }
        }

        return nullptr;
    }
}
