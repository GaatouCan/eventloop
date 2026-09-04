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


    class AbstractEventLoop : public EventLoop {

    public:
        AbstractEventLoop();
        ~AbstractEventLoop() override;

        [[nodiscard]] int32_t GetEventLoopID() const noexcept;

        shared_ptr<Executor> BuildExecutor() override;
        [[nodiscard]] shared_ptr<Executor> FindExecutor(const ExecutorID &id) const override;
        [[nodiscard]] vector<shared_ptr<Executor>> GetAllExecutors() const override;
        void ForEachExecutor(const function<bool(const shared_ptr<Executor> &)> &func) const override;

    protected:
        [[nodiscard]] shared_ptr<Executor> RandomExecutor() const;

        virtual shared_ptr<AbstractExecutor> CreateExecutor(const ExecutorID &id) = 0;
        virtual void DestroyExecutor(const ExecutorID &id);

    private:
        const int32_t loop_id_;

        IdentAllocator<int32_t, true> id_alloc_;

        mutable shared_mutex exec_mtx_;
        flat_hash_map<ExecutorID, shared_ptr<AbstractExecutor>> exec_map_;
    };
}
