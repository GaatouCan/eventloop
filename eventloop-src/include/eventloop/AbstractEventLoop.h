#pragma once

#include "EventLoop.h"
#include "AbstractExecutor.h"

#include <common/IdentFactory.h>
#include <common/IdentAllocator.h>

#include <shared_mutex>
#include <vector>
#include <absl/container/flat_hash_map.h>


namespace uranus::eventloop {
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


    /**
     * Base implementation that owns the executor registry and its identifiers.
     *
     * The registry deliberately keeps strong references while executors are
     * active. External users should keep weak_ptr<Executor> bindings so loop
     * shutdown can remove the registry ownership and expire those bindings.
     */
    template<ExecutorType T>
    class AbstractEventLoop : public EventLoop {

    public:
        AbstractEventLoop();
        ~AbstractEventLoop() override;

        /** Returns the identifier shared by every executor owned by this loop. */
        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        /** Creates an executor and installs the loop's strong registry reference. */
        template<class Derived, ExecutorType Ex, class ... Args>
        shared_ptr<Ex> BuildExecutor(Args &&... args);

        /** Looks up an executor under the registry's shared lock. */
        [[nodiscard]] shared_ptr<T> FindExecutor(const ExecutorID &id) const;

        /** Copies the current registry into a short-lived strong-reference snapshot. */
        [[nodiscard]] vector<shared_ptr<T>> GetAllExecutors() const;

    protected:
        /** Selects an arbitrary registered executor for loop-level submission. */
        [[nodiscard]] shared_ptr<T> RandomExecutor() const;

        virtual void RegisterExecutor(const shared_ptr<T> &exec);

        /** Removes registry ownership and recycles the executor identifier. */
        virtual void RemoveExecutor(const ExecutorID &id);

        virtual void RemoveExecutor(const shared_ptr<T> &exec);

    private:
        const int32_t loop_id_;
        IdentAllocator<int32_t, true> id_alloc_;

    protected:
        mutable shared_mutex exec_mtx_;
        flat_hash_map<ExecutorID, shared_ptr<T>> exec_map_;
    };

    template<ExecutorType T>
    AbstractEventLoop<T>::AbstractEventLoop()
        : loop_id_(detail::EventLoopIdentFactory::Instance().AcquireID()),
          id_alloc_(1) {
        static_assert(std::derived_from<T, AbstractExecutor>);
    }

    template<ExecutorType T>
    AbstractEventLoop<T>::~AbstractEventLoop() {
        detail::EventLoopIdentFactory::Instance().RecycleID(loop_id_);
    }

    template<ExecutorType T>
    int32_t AbstractEventLoop<T>::GetEventLoopID() const noexcept {
        return loop_id_;
    }

    template<ExecutorType T>
    template<class Derived, ExecutorType Ex, class ... Args>
    shared_ptr<Ex> AbstractEventLoop<T>::BuildExecutor(Args &&...args) {
        auto *self = dynamic_cast<Derived *>(this);
        if (self == nullptr) {
            throw std::bad_cast();
        }

        const int32_t idx = id_alloc_.AcquireID();
        const ExecutorID id(loop_id_, idx);

        auto exec = make_shared<Ex>(self, id, std::forward<Args>(args)...);

        if (exec == nullptr) {
            id_alloc_.RecycleID(idx);
            return nullptr;
        }

        // {
        //     unique_lock lock(exec_mtx_);
        //     exec_map_[id] = exec;
        // }

        return exec;
    }

    template<ExecutorType T>
    shared_ptr<T> AbstractEventLoop<T>::FindExecutor(const ExecutorID &id) const {
        // The returned strong reference is intended for immediate, bounded use.
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    template<ExecutorType T>
    vector<shared_ptr<T>> AbstractEventLoop<T>::GetAllExecutors() const {
        // Hold the registry lock only while copying a consistent snapshot.
        vector<shared_ptr<T>> result;

        {
            shared_lock lock(exec_mtx_);
            result.reserve(exec_map_.size());
            for (const auto &exec : exec_map_ | std::views::values) {
                result.emplace_back(exec);
            }
        }

        return result;
    }

    template<ExecutorType T>
    shared_ptr<T> AbstractEventLoop<T>::RandomExecutor() const {
        // Copy one temporary strong reference while the registry is stable.
        shared_lock lock(exec_mtx_);
        const auto it = exec_map_.begin();
        if (it == exec_map_.end()) {
            return nullptr;
        }
        return it->second;
    }

    template<ExecutorType T>
    void AbstractEventLoop<T>::RegisterExecutor(const shared_ptr<T> &exec) {
        if (exec == nullptr)
            return;

        unique_lock lock(exec_mtx_);
        exec_map_[exec->GetExecutorID()] = exec;
    }

    template<ExecutorType T>
    void AbstractEventLoop<T>::RemoveExecutor(const ExecutorID &id) {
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

    template<ExecutorType T>
    void AbstractEventLoop<T>::RemoveExecutor(const shared_ptr<T> &exec) {
        if (exec == nullptr)
            return;

        const auto id = exec->GetExecutorID();

        size_t count = 0;
        {
            unique_lock lock(exec_mtx_);
            count = exec_map_.erase(id);
        }

        // exec->Dispose();
        if (auto base = std::dynamic_pointer_cast<AbstractExecutor>(exec)) {
            base->Dispose();
        }

        if (count > 0)
            id_alloc_.RecycleID(id);
    }
}
