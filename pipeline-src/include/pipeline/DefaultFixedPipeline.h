#pragma once

#include "Pipeline.h"

#include <vector>
#include <memory>
#include <stdexcept>

#include "PipelineInboundHandler.h"
#include "PipelineOutboundHandler.h"

namespace uranus::pipeline {

    using std::vector;
    using std::unique_ptr;

    template<PipelineHandlerType T>
    class DefaultFixedPipeline : public virtual Pipeline<T> {

        struct PipelineNode final {
            // size_t index;
            int inbound_mask;
            int outbound_mask;
            unique_ptr<T> handler;
        };

    public:
        using HandlerType = kClearType<T>;

        DefaultFixedPipeline();
        ~DefaultFixedPipeline() override;

        Pipeline<HandlerType> &AddLast(HandlerType *handler) override;

        Pipeline<HandlerType> &AddFirst(HandlerType *handler) override;

        Pipeline<HandlerType> &RemoveFirst(HandlerType *handler) override;

        Pipeline<HandlerType> &RemoveLast(HandlerType *handler) override;

    protected:
        template<typename Func>
        void ForeachInboundHandler(int mask, Func &&func) const;

        template<typename Func>
        void ForeachOutboundHandler(int mask, Func &&func) const;

    private:
        vector<PipelineNode> nodes_;
    };

    template<PipelineHandlerType T>
    DefaultFixedPipeline<T>::DefaultFixedPipeline() {
    }

    template<PipelineHandlerType T>
    DefaultFixedPipeline<T>::~DefaultFixedPipeline() {
    }

    template<PipelineHandlerType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::AddLast(HandlerType *handler) {
        if (handler == nullptr)
            throw std::invalid_argument("Handler must not be nullptr");

        PipelineNode node;
        // node.index = nodes_.size();

        if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
            node.inbound_mask = inbound->GetInboundMask();
        }

        if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
            node.outbound_mask = outbound->GetOutboundMask();
        }

        node.handler = unique_ptr<T>(handler);
        nodes_.emplace_back(std::move(node));

        return *this;
    }

    template<PipelineHandlerType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::AddFirst(HandlerType *handler) {
        if (handler == nullptr)
            throw std::invalid_argument("Handler must not be nullptr");

        PipelineNode node;
        // node.index = nodes_.size();

        if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
            node.inbound_mask = inbound->GetInboundMask();
        }

        if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
            node.outbound_mask = outbound->GetOutboundMask();
        }

        node.handler = unique_ptr<T>(handler);
        nodes_.insert(nodes_.begin(), std::move(node));

        return *this;
    }

    template<PipelineHandlerType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::RemoveFirst(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T>
    Pipeline<typename DefaultFixedPipeline<T>::HandlerType> &DefaultFixedPipeline<T>::RemoveLast(HandlerType *handler) {
        return *this;
    }

    template<PipelineHandlerType T>
    template<typename Func>
    void DefaultFixedPipeline<T>::ForeachInboundHandler(int mask, Func &&func) const {
        for (const auto &node : nodes_) {
            if (node.inbound_mask == 0)
                continue;

            if (node.inbound_mask & mask) {
                HandlerType *handler = node.handler.get();
                if (const bool ret = std::invoke(func, handler); !ret)
                    return;
            }
        }
    }

    template<PipelineHandlerType T>
    template<typename Func>
    void DefaultFixedPipeline<T>::ForeachOutboundHandler(int mask, Func &&func) const {
        for (auto it = nodes_.crbegin(); it != nodes_.crend(); ++it) {
            const auto &node = *it;
            if (node.outbound_mask == 0)
                continue;

            if (node.outbound_mask & mask) {
                HandlerType *handler = node.handler.get();
                if (const bool ret = std::invoke(func, handler); !ret)
                    return;
            }
        }
    }
}
