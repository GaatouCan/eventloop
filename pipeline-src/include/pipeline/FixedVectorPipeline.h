#pragma once

#include "Pipeline.h"
#include "FixedVectorPipelineContext.h"
#include "PipelineInboundHandler.h"
#include "PipelineOutboundHandler.h"

#include <vector>
#include <memory>
#include <stdexcept>


namespace uranus::pipeline {

    using std::vector;
    using std::unique_ptr;

    template<PipelineHandlerType T, PipelineContextType<T> C>
    class FixedVectorPipeline : public virtual Pipeline<T> {

    };

    // template<PipelineHandlerType T>
    // class FixedVectorPipeline : public virtual Pipeline<T> {
    // public:
    //     using HandlerType = kClearType<T>;
    //
    //     FixedVectorPipeline();
    //     ~FixedVectorPipeline() override;
    //
    //     Pipeline<HandlerType> &AddLast(HandlerType *handler) override;
    //     Pipeline<HandlerType> &AddFirst(HandlerType *handler) override;
    //
    //     Pipeline<HandlerType> &RemoveFirst(HandlerType *handler) override;
    //     Pipeline<HandlerType> &RemoveLast(HandlerType *handler) override;
    //
    //     Pipeline<HandlerType> &AddBefore(const std::string &name, HandlerType *handler) override;
    //     Pipeline<HandlerType> &AddAfter(const std::string &name, HandlerType *handler) override;
    //
    //     Pipeline<HandlerType> &Remove(const std::string &name) override;
    //
    // protected:
    //     template<typename Func>
    //     void ForeachInboundHandler(int mask, Func &&func) const;
    //
    //     template<typename Func>
    //     void ForeachOutboundHandler(int mask, Func &&func) const;
    //
    // private:
    //     struct PipelineNode final {
    //         std::string name;
    //         int inbound_mask = 0;
    //         int outbound_mask = 0;
    //         unique_ptr<HandlerType> handler;
    //     };
    //
    //     vector<PipelineNode> nodes_;
    // };
    //
    // template<PipelineHandlerType T>
    // FixedVectorPipeline<T>::FixedVectorPipeline() {
    // }
    //
    // template<PipelineHandlerType T>
    // FixedVectorPipeline<T>::~FixedVectorPipeline() {
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::AddLast(HandlerType *handler) {
    //     if (handler == nullptr)
    //         throw std::invalid_argument("Handler must not be nullptr");
    //
    //     PipelineNode node;
    //     // node.index = nodes_.size();
    //
    //     if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
    //         node.inbound_mask = inbound->GetInboundMask();
    //     }
    //
    //     if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
    //         node.outbound_mask = outbound->GetOutboundMask();
    //     }
    //
    //     node.handler = unique_ptr<HandlerType>(handler);
    //     nodes_.emplace_back(std::move(node));
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::AddFirst(HandlerType *handler) {
    //     if (handler == nullptr)
    //         throw std::invalid_argument("Handler must not be nullptr");
    //
    //     PipelineNode node;
    //     // node.index = nodes_.size();
    //
    //     if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
    //         node.inbound_mask = inbound->GetInboundMask();
    //     }
    //
    //     if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
    //         node.outbound_mask = outbound->GetOutboundMask();
    //     }
    //
    //     node.handler = unique_ptr<HandlerType>(handler);
    //     nodes_.insert(nodes_.begin(), std::move(node));
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::RemoveFirst(HandlerType *handler) {
    //     if (handler == nullptr) {
    //         return *this;
    //     }
    //
    //     std::erase_if(nodes_, [&](const auto &node) {
    //         return node.handler.get() == handler;
    //     });
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::RemoveLast(HandlerType *handler) {
    //     if (handler == nullptr) {
    //         return *this;
    //     }
    //
    //     for (auto it = nodes_.end(); it != nodes_.begin();) {
    //         --it;
    //         if (it->handler.get() == handler) {
    //             nodes_.erase(it);
    //             break;
    //         }
    //     }
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::AddBefore(
    //     const std::string &name,
    //     HandlerType *handler
    // ) {
    //     if (name.empty()) {
    //         this->AddFirst(handler);
    //         return *this;
    //     }
    //
    //     const auto it = std::find_if(nodes_.begin(), nodes_.end(), [&](const auto &node) {
    //         return !node.name.empty() && node.name == name;
    //     });
    //
    //     if (it == nodes_.end()) {
    //         this->AddLast(handler);
    //         return *this;
    //     }
    //
    //     PipelineNode node;
    //
    //     if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
    //         node.inbound_mask = inbound->GetInboundMask();
    //     }
    //
    //     if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
    //         node.outbound_mask = outbound->GetOutboundMask();
    //     }
    //
    //     node.name = name;
    //     node.handler = unique_ptr<HandlerType>(handler);
    //
    //     nodes_.insert(--it, node);
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::AddAfter(
    //     const std::string &name,
    //     HandlerType *handler
    // ) {
    //     if (name.empty()) {
    //         this->AddLast(handler);
    //         return *this;
    //     }
    //
    //     const auto it = std::find_if(nodes_.begin(), nodes_.end(), [&](const auto &node) {
    //         return !node.name.empty() && node.name == name;
    //     });
    //
    //     if (it == nodes_.end()) {
    //         this->AddLast(handler);
    //         return *this;
    //     }
    //
    //     PipelineNode node;
    //
    //     if (const auto *inbound = dynamic_cast<PipelineInboundHandler *>(handler)) {
    //         node.inbound_mask = inbound->GetInboundMask();
    //     }
    //
    //     if (const auto *outbound = dynamic_cast<PipelineOutboundHandler *>(handler)) {
    //         node.outbound_mask = outbound->GetOutboundMask();
    //     }
    //
    //     node.name = name;
    //     node.handler = unique_ptr<HandlerType>(handler);
    //
    //     nodes_.insert(it, node);
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // Pipeline<typename FixedVectorPipeline<T>::HandlerType> &FixedVectorPipeline<T>::Remove(const std::string &name) {
    //     if (name.empty()) {
    //         return *this;
    //     }
    //
    //     std::erase_if(nodes_, [name](const PipelineNode &node) {
    //         return node.name == name;
    //     });
    //
    //     return *this;
    // }
    //
    // template<PipelineHandlerType T>
    // template<typename Func>
    // void FixedVectorPipeline<T>::ForeachInboundHandler(int mask, Func &&func) const {
    //     for (const auto &node : nodes_) {
    //         if (node.inbound_mask == 0)
    //             continue;
    //
    //         if (node.inbound_mask & mask) {
    //             HandlerType *handler = node.handler.get();
    //             if (const bool ret = std::invoke(func, node.name, handler); !ret)
    //                 return;
    //         }
    //     }
    // }
    //
    // template<PipelineHandlerType T>
    // template<typename Func>
    // void FixedVectorPipeline<T>::ForeachOutboundHandler(int mask, Func &&func) const {
    //     for (auto it = nodes_.crbegin(); it != nodes_.crend(); ++it) {
    //         const auto &node = *it;
    //         if (node.outbound_mask == 0)
    //             continue;
    //
    //         if (node.outbound_mask & mask) {
    //             HandlerType *handler = node.handler.get();
    //             if (const bool ret = std::invoke(func, node.name, handler); !ret)
    //                 return;
    //         }
    //     }
    // }
}
