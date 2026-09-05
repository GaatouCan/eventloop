#pragma once

#include "EventLoop.h"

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

    class AbstractExecutor;


    /**
     * Base implementation that owns the executor registry and its identifiers.
     *
     * The registry deliberately keeps strong references while executors are
     * active. External users should keep weak_ptr<Executor> bindings so loop
     * shutdown can remove the registry ownership and expire those bindings.
     */
    class AbstractEventLoop : public EventLoop {

    public:
        AbstractEventLoop();
        ~AbstractEventLoop() override;

        /** Returns the identifier shared by every executor owned by this loop. */
        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        /** Creates an executor and installs the loop's strong registry reference. */
        shared_ptr<Executor> BuildExecutor() override;

        /** Looks up an executor under the registry's shared lock. */
        [[nodiscard]] shared_ptr<Executor> FindExecutor(const ExecutorID &id) const override;

        /** Copies the current registry into a short-lived strong-reference snapshot. */
        [[nodiscard]] vector<shared_ptr<Executor>> GetAllExecutors() const override;

    protected:
        /** Selects an arbitrary registered executor for loop-level submission. */
        [[nodiscard]] shared_ptr<Executor> RandomExecutor() const;

        /** Constructs the concrete executor paired with this event-loop type. */
        virtual shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) = 0;

        /** Removes registry ownership and recycles the executor identifier. */
        virtual void DestroyExecutor(const ExecutorID &id);

        virtual void DestroyExecutor(const shared_ptr<AbstractExecutor> &exec);

    private:
        const int32_t loop_id_;

        IdentAllocator<int32_t, true> id_alloc_;

    protected:
        mutable shared_mutex exec_mtx_;
        flat_hash_map<ExecutorID, shared_ptr<AbstractExecutor>> exec_map_;
    };
}
