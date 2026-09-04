#include "eventloop/AbstractEventLoop.h"
#include "eventloop/AbstractExecutor.h"

namespace uranus::eventloop {
    namespace detail {
        EventLoopIdentFactory::EventLoopIdentFactory() = default;
        EventLoopIdentFactory::~EventLoopIdentFactory() = default;

        bool EventLoopIdentFactory::IsInitial() const noexcept {
            return next_id_.load() != 0;
        }

        void EventLoopIdentFactory::Initial() {
            next_id_.store(1);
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
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    vector<shared_ptr<Executor> > AbstractEventLoop::GetAllExecutors() const {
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

    void AbstractEventLoop::ForEachExecutor(const function<bool(const shared_ptr<Executor> &)> &func) const {
        shared_lock lock(exec_mtx_);
        for (const auto &exec : exec_map_ | std::views::values) {
            if (!func(exec))
                return;
        }
    }

    shared_ptr<Executor> AbstractEventLoop::RandomExecutor() const {
        shared_lock lock(exec_mtx_);
        const auto it = exec_map_.begin();
        if (it == exec_map_.end()) {
            return nullptr;
        }
        return it->second;
    }

    void AbstractEventLoop::DestroyExecutor(const ExecutorID &id) {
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
