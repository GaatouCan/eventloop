#pragma once

#include "eventloop.export.h"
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
     * BuildExecutor only allocates an ID and constructs an executor. Registration
     * during Start gives the registry a strong reference until RemoveExecutor.
     * The creator retains ownership through startup; later application bindings
     * use weak_ptr and acquire a temporary strong reference for each operation.
     */
    template<class Derived, class Ex>
    class AbstractEventLoop : public EventLoop<Ex> {

    public:
        using ExecutorType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<Ex>>>;
        using ExecutableType = typename ExecutorType::ExecutableType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        /** Returns the identifier shared by every executor owned by this loop. */
        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        /**
         * Constructs Ex with a Derived loop pointer and a new ID, without registering it.
         * The caller retains ownership through configuration and Start. Abandoning an
         * unstarted executor destroys it normally without Dispose or ID recycling.
         */
        template<class ... Args>
        shared_ptr<ExecutorType> BuildExecutor(Args &&... args);

        /** Returns a retained registry entry, or nullptr if the ID is not registered. */
        [[nodiscard]] shared_ptr<ExecutorType> FindExecutor(const ExecutorID &id) const override;

        /** Returns a snapshot whose strong references keep the listed executors alive. */
        [[nodiscard]] vector<shared_ptr<ExecutorType>> GetAllExecutors() const override;

    protected:
        /** Returns the first registry entry, or nullptr when empty; selection follows map iteration order. */
        [[nodiscard]] shared_ptr<Ex> RandomExecutor() const;

        /** Stores a nonnull executor under the registry lock; derived classes handle activation and scheduling. */
        virtual void RegisterExecutor(const shared_ptr<Ex> &exec);

        /** Unregisters the ID, invokes Dispose outside the registry lock, then recycles its index. */
        virtual void RemoveExecutor(const ExecutorID &id);

        /** Removes a retained executor with the same cleanup sequence; absent entries require no cleanup. */
        virtual void RemoveExecutor(const shared_ptr<Ex> &exec);

    private:
        /** Allocated by the process-wide factory and recycled when this loop is destroyed. */
        const int32_t loop_id_;
        /** Allocates per-loop executor indices; indices abandoned before Start are intentionally not recycled. */
        IdentAllocator<int32_t, true> id_alloc_;

    protected:
        /** Protects registry access; Dispose runs after this lock has been released. */
        mutable shared_mutex exec_mtx_;
        /** Strong references acquired by registration; BuildExecutor alone does not insert an entry. */
        flat_hash_map<ExecutorID, shared_ptr<Ex>> exec_map_;
    };

    template<class Derived, class Ex>
    AbstractEventLoop<Derived, Ex>::AbstractEventLoop()
        : loop_id_(detail::EventLoopIdentFactory::Instance().AcquireID()),
          id_alloc_(1) {
        static_assert(std::derived_from<Ex, AbstractExecutor<ExecutableType, Derived>>);
    }

    template<class Derived, class Ex>
    AbstractEventLoop<Derived, Ex>::~AbstractEventLoop() {
        detail::EventLoopIdentFactory::Instance().RecycleID(loop_id_);
    }

    template<class Derived, class Ex>
    int32_t AbstractEventLoop<Derived, Ex>::GetEventLoopID() const noexcept {
        return loop_id_;
    }

    template<class Derived, class Ex>
    template<class... Args>
    shared_ptr<typename AbstractEventLoop<Derived, Ex>::ExecutorType> AbstractEventLoop<Derived, Ex>::BuildExecutor(Args &&...args) {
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

        return exec;
    }

    template<class Derived, class Ex>
    shared_ptr<typename AbstractEventLoop<Derived, Ex>::ExecutorType> AbstractEventLoop<Derived, Ex>::FindExecutor(const ExecutorID &id) const {
        // The returned strong reference is intended for immediate, bounded use.
        std::shared_lock lock(exec_mtx_);
        const auto it = exec_map_.find(id);
        return it == exec_map_.end() ? nullptr : it->second;
    }

    template<class Derived, class Ex>
    vector<shared_ptr<typename AbstractEventLoop<Derived, Ex>::ExecutorType>> AbstractEventLoop<Derived, Ex>::GetAllExecutors() const {
        // Hold the registry lock only while copying a consistent snapshot.
        vector<shared_ptr<ExecutorType>> result;

        {
            shared_lock lock(exec_mtx_);
            result.reserve(exec_map_.size());
            for (const auto &exec : exec_map_ | std::views::values) {
                result.emplace_back(exec);
            }
        }

        return result;
    }

    template<class Derived, class Ex>
    shared_ptr<Ex> AbstractEventLoop<Derived, Ex>::RandomExecutor() const {
        // Copy one temporary strong reference while the registry is stable.
        shared_lock lock(exec_mtx_);
        const auto it = exec_map_.begin();
        if (it == exec_map_.end()) {
            return nullptr;
        }
        return it->second;
    }

    template<class Derived, class Ex>
    void AbstractEventLoop<Derived, Ex>::RegisterExecutor(const shared_ptr<Ex> &exec) {
        if (exec == nullptr)
            return;

        unique_lock lock(exec_mtx_);
        exec_map_[exec->GetExecutorID()] = exec;
    }

    template<class Derived, class Ex>
    void AbstractEventLoop<Derived, Ex>::RemoveExecutor(const ExecutorID &id) {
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
            id_alloc_.RecycleID(id.index);
        }
    }

    template<class Derived, class Ex>
    void AbstractEventLoop<Derived, Ex>::RemoveExecutor(const shared_ptr<Ex> &exec) {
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

        id_alloc_.RecycleID(id.index);
    }
}
