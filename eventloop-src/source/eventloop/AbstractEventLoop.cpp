#include "eventloop/AbstractEventLoop.h"
#include "eventloop/AbstractExecutor.h"

namespace uranus::actor {

    AbstractEventLoop::EventLoopIdentFactory::EventLoopIdentFactory() = default;
    AbstractEventLoop::EventLoopIdentFactory::~EventLoopIdentFactory() = default;

    bool AbstractEventLoop::EventLoopIdentFactory::IsInitial() const noexcept {
        return next_id_.load() != 0;
    }

    void AbstractEventLoop::EventLoopIdentFactory::Initial() {
        next_id_.store(1);
    }

    AbstractEventLoop::AbstractEventLoop()
        : loop_id_(EventLoopIdentFactory::Instance().AcquireID()),
          id_alloc_(1) {
    }

    AbstractEventLoop::~AbstractEventLoop() = default;

    shared_ptr<Executor> AbstractEventLoop::BuildExecutor() {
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

    shared_ptr<Executor> AbstractEventLoop::FindExecutor(const ExecutorID &id) const {
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    vector<shared_ptr<Executor>> AbstractEventLoop::GetAllExecutors() const {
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

    int32_t AbstractEventLoop::GetEventLoopID() const noexcept {
        return loop_id_;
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
