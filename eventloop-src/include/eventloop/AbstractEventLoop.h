#pragma once

#include "eventloop.export.h"

#include "AbstractExecutor.h"
#include "EventLoop.h"

#include <common/IdentAllocator.h>
#include <common/IdentFactory.h>

#include <shared_mutex>
#include <vector>
#include <absl/container/flat_hash_map.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>


namespace uranus::eventloop {
    namespace detail {
        class EVENTLOOP_API EventLoopIdentFactory final : public IdentFactory<int32_t> {

            EventLoopIdentFactory();
            ~EventLoopIdentFactory() override;

        public:
            static EventLoopIdentFactory *Instance();
        };
    }

    using std::shared_mutex;
    using std::unique_lock;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_map;


    template<ExecutorType Exec>
    class AbstractEventLoop : public virtual EventLoop<typename Exec::ExecutableType> {

    public:
        using ExecutorType = kClearType<Exec>;
        using ExecutableType = ExecutorType::ExecutableType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        template<class LoopType, class T, class... Args>
        shared_ptr<kClearType<T>> BuildExecutor(Args &&... args);

        [[nodiscard]] shared_ptr<Executor<ExecutableType>> FindExecutor(const ExecutorID &id) const override;
        [[nodiscard]] vector<shared_ptr<Executor<ExecutableType>>> GetAllExecutors() const override;

        [[nodiscard]] shared_ptr<spdlog::logger> GetLogger() const noexcept { return logger_; }

    protected:
        [[nodiscard]] shared_ptr<ExecutorType> RandomExecutor() const;

        virtual void RegisterExecutor(const shared_ptr<ExecutorType> &exec);

        virtual void RemoveExecutor(const ExecutorID &id);
        virtual void RemoveExecutor(const shared_ptr<ExecutorType> &exec);

    private:
        shared_ptr<spdlog::logger> logger_;

        const int32_t loop_id_;
        IdentAllocator<int32_t, true> id_alloc_;

    protected:
        mutable shared_mutex exec_mtx_;
        flat_hash_map<ExecutorID, shared_ptr<ExecutorType>> exec_map_;
    };

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::AbstractEventLoop()
        : loop_id_(detail::EventLoopIdentFactory::Instance()->AcquireID()),
          id_alloc_(1) {
        static_assert(std::derived_from<ExecutorType, Executor<ExecutableType>>);

        logger_ = spdlog::stdout_color_mt(fmt::format("eventloop-{}", loop_id_));
        logger_->set_level(spdlog::level::info);

        SPDLOG_LOGGER_INFO(logger_, "EventLoop created: {}", loop_id_);
    }

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::~AbstractEventLoop() {
        SPDLOG_LOGGER_INFO(logger_, "EventLoop[{}] destroyed", loop_id_);
        detail::EventLoopIdentFactory::Instance()->RecycleID(loop_id_);
    }

    template<ExecutorType Ex>
    int32_t AbstractEventLoop<Ex>::GetEventLoopID() const noexcept {
        return loop_id_;
    }

    template<ExecutorType Ex>
    template<class LoopType, class T, class... Args>
    shared_ptr<kClearType<T>> AbstractEventLoop<Ex>::BuildExecutor(Args &&...args) {
        static_assert(std::derived_from<kClearType<T>, ExecutorType>);
        static_assert(std::derived_from<LoopType, EventLoop<ExecutableType>>);

        auto *self = dynamic_cast<LoopType *>(this);
        if (self == nullptr) {
            throw std::bad_cast();
        }

        const int32_t idx = id_alloc_.AcquireID();
        const ExecutorID id(loop_id_, idx);

        auto exec = make_shared<kClearType<T>>(self, id, std::forward<Args>(args)...);

        if (exec == nullptr) {
            id_alloc_.RecycleID(idx);
            return nullptr;
        }

        SPDLOG_LOGGER_INFO(logger_, "EventLoop[{}] creat executor: {}", loop_id_, id.index);
        return exec;
    }

    template<ExecutorType Ex>
    shared_ptr<Executor<typename AbstractEventLoop<Ex>::ExecutableType>> AbstractEventLoop<Ex>::FindExecutor(const ExecutorID &id) const {
        // The returned strong reference is intended for immediate, bounded use.
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    template<ExecutorType Ex>
    vector<shared_ptr<Executor<typename AbstractEventLoop<Ex>::ExecutableType>>> AbstractEventLoop<Ex>::GetAllExecutors() const {
        // Hold the registry lock only while copying a consistent snapshot.
        vector<shared_ptr<Executor<ExecutableType>>> result;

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
    shared_ptr<typename AbstractEventLoop<Ex>::ExecutorType> AbstractEventLoop<Ex>::RandomExecutor() const {
        // Copy one temporary strong reference while the registry is stable.
        shared_lock lock(exec_mtx_);
        const auto it = exec_map_.begin();
        if (it == exec_map_.end()) {
            return nullptr;
        }
        return it->second;
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::RegisterExecutor(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        unique_lock lock(exec_mtx_);
        exec_map_[exec->GetExecutorID()] = exec;
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::RemoveExecutor(const ExecutorID &id) {
        // Removing registry ownership still lets existing strong references postpone object destruction.
        shared_ptr<Ex> exec;

        {
            unique_lock lock(exec_mtx_);
            if (const auto it = exec_map_.find(id); it != exec_map_.end()) {
                exec = it->second;
                exec_map_.erase(it);
            }
        }

        if (exec != nullptr) {
            exec->Dispose();

            SPDLOG_LOGGER_INFO(logger_, "EventLoop[{}] remove executor: {}", loop_id_, id.index);
            id_alloc_.RecycleID(id.index);
        }
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::RemoveExecutor(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        const auto id = exec->GetExecutorID();

        size_t count = 0;
        {
            unique_lock lock(exec_mtx_);
            count = exec_map_.erase(id);
        }

        exec->Dispose();

        // An executor abandoned before Start has no registry ownership or disposal callback.
        if (count == 0)
            return;

        SPDLOG_LOGGER_INFO(logger_, "EventLoop[{}] remove executor: {}", loop_id_, id.index);
        id_alloc_.RecycleID(id.index);
    }
}
