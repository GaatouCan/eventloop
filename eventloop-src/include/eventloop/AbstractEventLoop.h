#pragma once

#include "eventloop/eventloop.export.h"

#include "eventloop/AbstractExecutor.h"
#include "eventloop/EventLoop.h"

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <common/IdentAllocator.h>
#include <common/IdentFactory.h>


namespace uranus::eventloop {

    using common::IdentAllocator;
    using common::IdentFactory;
    using std::shared_mutex;
    using std::lock_guard;
    using std::unique_lock;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_map;

    namespace detail {
        class EVENTLOOP_API EventLoopIdentFactory final : public IdentFactory<int32_t> {

            EventLoopIdentFactory();
            ~EventLoopIdentFactory() override;

        public:
            static EventLoopIdentFactory *instance();
        };
    }

    template<ExecutorType Exec>
    class AbstractEventLoop : public virtual EventLoop<typename Exec::ExecutableType> {

    public:
        using ExecutorType = kClearType<Exec>;
        using ExecutableType = ExecutorType::ExecutableType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        [[nodiscard]] int32_t id() const override;

        template<class LoopType, class T, class... Args>
        shared_ptr<kClearType<T>> buildExecutor(Args &&... args);

        [[nodiscard]] shared_ptr<ExecutorType> findExecutor(const ExecutorID &id) const;
        [[nodiscard]] shared_ptr<Executor<ExecutableType>> find(const ExecutorID &id) const override;

    protected:
        virtual void emplace(const shared_ptr<ExecutorType> &exec);

        virtual void remove(const ExecutorID &id);
        virtual void remove(ExecutorType *exec);
        virtual void remove(const shared_ptr<ExecutorType> &exec);

    private:
        const int32_t id_;
        IdentAllocator<int32_t, true> idAlloc_;

    protected:
        mutable shared_mutex execMutex_;
        flat_hash_map<ExecutorID, shared_ptr<ExecutorType>> executors_;
    };
}

#include "eventloop/internal/AbstractEventloop.inl"
