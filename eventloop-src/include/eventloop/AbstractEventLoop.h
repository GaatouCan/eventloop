#pragma once

#include "eventloop/EventLoop.h"
#include "eventloop/AbstractExecutor.h"

#include <common/IdentFactory.h>
#include <common/IdentAllocator.h>

#include <shared_mutex>
#include <vector>
#include <absl/container/flat_hash_map.h>


namespace uranus::actor {
    namespace detail {
        class EVENTLOOP_API EventLoopIdentFactory final : public IdentFactory<int32_t> {

            EventLoopIdentFactory();
            ~EventLoopIdentFactory() override;

        protected:
            [[nodiscard]] bool IsInitial() const noexcept override;
            void Initial() override;
        };
    }

    using std::shared_mutex;
    using std::unique_lock;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_map;


    template<class Ex>
    concept ExecutorType = requires {
        typename Ex::ElemType;
    } && std::derived_from<Ex, AbstractExecutor<typename Ex::ElemType>>;


    template<ExecutorType Ex>
    class AbstractEventLoop : public EventLoop {

    public:
        using ElemType = Ex::ElemType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        shared_ptr<Ex> BuildExecutor() override;
        [[nodiscard]] shared_ptr<Ex> FindExecutor(const ExecutorID &id) const override;
        [[nodiscard]] vector<shared_ptr<Ex>> GetAllExecutors() const override;

        void Execute(ElemType &&elem);

    protected:
        virtual shared_ptr<Ex> CreateExecutor(const ExecutorID &id) = 0;
        virtual void DestroyExecutor(const ExecutorID &id);

    private:
        const int32_t loop_id_;

        IdentAllocator<int32_t, true> id_alloc_;

        mutable shared_mutex exec_mtx_;
        flat_hash_map<ExecutorID, shared_ptr<Ex>> exec_map_;
    };

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::AbstractEventLoop()
        : loop_id_(detail::EventLoopIdentFactory::Instance().AcquireID()),
          id_alloc_(1) {
    }

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::~AbstractEventLoop() {
        detail::EventLoopIdentFactory::Instance().RecycleID(loop_id_);
    }

    template<ExecutorType Ex>
    int32_t AbstractEventLoop<Ex>::GetEventLoopID() const noexcept {
        return loop_id_;
    }

    template<ExecutorType Ex>
    shared_ptr<Ex> AbstractEventLoop<Ex>::BuildExecutor() {
        const int32_t id = id_alloc_.AcquireID();
        const ExecutorID eid(loop_id_, id);

        auto exec = this->CreateExecutor(eid);
        if (exec == nullptr) {
            id_alloc_.RecycleID(id);
            return nullptr;
        }

        {
            unique_lock lock(exec_mtx_);
            exec_map_[eid] = exec;
        }

        return exec;
    }

    template<ExecutorType Ex>
    shared_ptr<Ex> AbstractEventLoop<Ex>::FindExecutor(const ExecutorID &id) const {
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    template<ExecutorType Ex>
    vector<shared_ptr<Ex>> AbstractEventLoop<Ex>::GetAllExecutors() const {
        vector<shared_ptr<Executor>> result;

        {
            shared_lock lock(exec_mtx_);
            result.reserve(exec_map_.size());
            for (const auto &exec : exec_map_ | std::views::values) {
                result.emplace_back(exec);
            }
        }

        return result;
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::Execute(ElemType &&elem) {
        shared_ptr<Ex> exec;

        {
            shared_lock lock(exec_mtx_);
            if (!exec_map_.empty()) {
                exec = exec_map_.begin()->second;
            }
        }

        if (exec != nullptr) {
            exec->Execute(std::move(elem));
        }
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::DestroyExecutor(const ExecutorID &id) {
        size_t count = 0;

        {
            unique_lock lock(exec_mtx_);
            count = exec_map_.erase(id);
        }

        if (count > 0) {
            id_alloc_.RecycleID(id.index);
        }
    }
}
