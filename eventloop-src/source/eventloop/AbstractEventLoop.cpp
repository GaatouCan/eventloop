#include "eventloop/AbstractEventLoop.h"
#include "eventloop/AbstractExecutor.h"

namespace uranus::eventloop {
    namespace detail {
        EventLoopIdentFactory::EventLoopIdentFactory() = default;
        EventLoopIdentFactory::~EventLoopIdentFactory() = default;

        bool EventLoopIdentFactory::IsInitial() const noexcept {
            return next_id_.load(std::memory_order_relaxed) != 0;
        }

        void EventLoopIdentFactory::Initial() {
            next_id_.store(1, std::memory_order_relaxed);
        }
    }

    AbstractEventLoop::AbstractEventLoop()
        : loop_id_(detail::EventLoopIdentFactory::Instance().AcquireID()),
          id_alloc_(1) {
    }

    AbstractEventLoop::~AbstractEventLoop() {
        detail::EventLoopIdentFactory::Instance().RecycleID(loop_id_);
    }

    int32_t AbstractEventLoop::GetEventLoopID() const noexcept {
        return loop_id_;
    }

    shared_ptr<Executor> AbstractEventLoop::BuildExecutor() {
        // Reserve the ID before construction, then publish one registry-owned reference.
        const int32_t idx = id_alloc_.AcquireID();
        const ExecutorID id(loop_id_, idx);

        auto exec = this->CreateExecutor(id);
        if (exec == nullptr) {
            id_alloc_.RecycleID(idx);
            return nullptr;
        }

        {
            unique_lock lock(exec_mtx_);
            exec_map_[id] = exec;
        }

        return exec;
    }

    shared_ptr<Executor> AbstractEventLoop::FindExecutor(const ExecutorID &id) const {
        // The returned strong reference is intended for immediate, bounded use.
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    vector<shared_ptr<Executor> > AbstractEventLoop::GetAllExecutors() const {
        // Hold the registry lock only while copying a consistent snapshot.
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

    shared_ptr<Executor> AbstractEventLoop::RandomExecutor() const {
        // Copy one temporary strong reference while the registry is stable.
        shared_lock lock(exec_mtx_);
        const auto it = exec_map_.begin();
        if (it == exec_map_.end()) {
            return nullptr;
        }
        return it->second;
    }

    void AbstractEventLoop::DestroyExecutor(const ExecutorID &id) {
        // Removing the registry entry allows weak application bindings to expire.
        shared_ptr<AbstractExecutor> exec;

        {
            unique_lock lock(exec_mtx_);
            if (const auto it = exec_map_.find(id); it != exec_map_.end()) {
                exec = it->second;
                exec_map_.erase(it);
            }
        }

        if (exec != nullptr) {
            exec->Dispose();
            id_alloc_.RecycleID(id.index);
        }
    }

    void AbstractEventLoop::DestroyExecutor(const shared_ptr<AbstractExecutor> &exec) {
        if (exec == nullptr)
            return;

        const auto id = exec->GetExecutorID();

        size_t count = 0;
        {
            unique_lock lock(exec_mtx_);
            count = exec_map_.erase(id);
        }

        exec->Dispose();

        if (count > 0)
            id_alloc_.RecycleID(id);
    }
}
