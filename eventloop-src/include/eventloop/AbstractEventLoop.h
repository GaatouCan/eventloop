#pragma once

#include "AbstractExecutor.h"
#include "EventLoop.h"

#include <shared_mutex>
#include <vector>
#include <absl/container/flat_hash_set.h>
#include <spdlog/spdlog.h>


namespace uranus::eventloop {

    using std::shared_mutex;
    using std::unique_lock;
    using std::lock_guard;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_set;

    template<ExecutorType Exec>
    class AbstractEventLoop : public virtual EventLoop<typename Exec::ExecutableType> {

    public:
        using ExecutorType = kClearType<Exec>;
        using ExecutableType = ExecutorType::ExecutableType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        template<class LoopType, class T, class... Args>
        shared_ptr<kClearType<T>> buildExecutor(Args &&... args);

        // [[nodiscard]] vector<shared_ptr<Executor<ExecutableType>>> getAllExecutors() const override;

    protected:
        // [[nodiscard]] shared_ptr<ExecutorType> randomExecutor() const;

        virtual void emplace(const shared_ptr<ExecutorType> &exec);

        virtual void remove(const shared_ptr<ExecutorType> &exec);
        virtual void remove(ExecutorType *exec);

    protected:
        mutable shared_mutex exec_mtx_;
        flat_hash_set<shared_ptr<ExecutorType>> executors_;
    };

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::AbstractEventLoop() {
        static_assert(std::derived_from<ExecutorType, Executor<ExecutableType>>);
        SPDLOG_INFO("EventLoop[{:p}] created", static_cast<const void *>(this));
    }

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::~AbstractEventLoop() {
        SPDLOG_INFO("EventLoop[{:p}] destroyed", static_cast<const void *>(this));
    }

    template<ExecutorType Ex>
    template<class LoopType, class T, class... Args>
    shared_ptr<kClearType<T>> AbstractEventLoop<Ex>::buildExecutor(Args &&...args) {
        static_assert(std::derived_from<kClearType<T>, ExecutorType>);
        static_assert(std::derived_from<LoopType, EventLoop<ExecutableType>>);

        auto *self = dynamic_cast<LoopType *>(this);
        if (self == nullptr) {
            throw std::bad_cast();
        }

        auto exec = make_shared<kClearType<T>>(self, std::forward<Args>(args)...);

        SPDLOG_INFO("EventLoop[{:p}] create executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(exec.get()));
        return exec;
    }

    // template<ExecutorType Ex>
    // vector<shared_ptr<Executor<typename AbstractEventLoop<Ex>::ExecutableType>>> AbstractEventLoop<Ex>::getAllExecutors() const {
    //     // Hold the registry lock only while copying a consistent snapshot.
    //     vector<shared_ptr<Executor<ExecutableType>>> result;
    //
    //     {
    //         shared_lock lock{exec_mtx_};
    //         result.reserve(executors_.size());
    //         for (const auto &exec : executors_) {
    //             result.emplace_back(exec);
    //         }
    //     }
    //
    //     return result;
    // }

    // template<ExecutorType Ex>
    // shared_ptr<typename AbstractEventLoop<Ex>::ExecutorType> AbstractEventLoop<Ex>::randomExecutor() const {
    //     // Copy one temporary strong reference while the registry is stable.
    //     shared_lock lock{exec_mtx_};
    //     const auto it = executors_.begin();
    //     if (it == executors_.end()) {
    //         return nullptr;
    //     }
    //     return *it;
    // }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::emplace(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        lock_guard lock{exec_mtx_};
        executors_.insert(exec);
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::remove(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        size_t count = 0;

        {
            lock_guard lock{exec_mtx_};
            count = executors_.erase(exec.get());
        }

        if (count > 0) {
            SPDLOG_INFO("EventLoop[{:p}] remove executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(exec.get()));
            exec->dispose();
        }
    }

    template<ExecutorType Exec>
    void AbstractEventLoop<Exec>::remove(ExecutorType *exec) {
        if (exec == nullptr)
            return;

        shared_ptr<ExecutorType> ptr = nullptr;

        {
            lock_guard lock{exec_mtx_};
            const auto it = executors_.find(exec);
            if (it != executors_.end()) {
                ptr = *it;
                executors_.erase(it);
            }
        }

        if (ptr != nullptr) {
            SPDLOG_INFO("EventLoop[{:p}] remove executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(ptr.get()));
            ptr->dispose();
        }
    }
}
