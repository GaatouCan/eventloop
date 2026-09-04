#pragma once

#include "AbstractExecutor.h"

#include <common/internal/ConcurrentQueue.h>
#include <functional>


namespace uranus::eventloop {

    namespace detail {
        enum class DefaultExecutorState {
            kIdle,
            kPending,
            kRunning,
            kDirty,
            kTerminated,
        };
    }

    using std::move_only_function;
    using std::function;
    using moodycamel::ConcurrentQueue;
    using MoveOnlyRunnable = move_only_function<void()>;
    using Runnable = function<void()>;

    template<class T>
    class DefaultEventLoop;

    template<class T>
    class DefaultExecutor : public AbstractExecutor {

        template<class U>
        friend class DefaultEventLoop;

    public:
        using ExecutableType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;
        using EventLoopType = DefaultEventLoop<ExecutableType>;

        DefaultExecutor() = delete;

        DefaultExecutor(EventLoopType *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        void Execute(ExecutableType &&elem);
        void Dispose(const Runnable &func);

        void Shutdown() override;

    protected:
        bool Process(int weight) override;

        virtual void OnExecute(ExecutableType &&elem) = 0;

    private:
        atomic<detail::DefaultExecutorState> state_;
        ConcurrentQueue<ExecutableType> queue_;

        Runnable close_cb_;
    };

    template<class T>
    DefaultExecutor<T>::DefaultExecutor(EventLoopType *loop, const ExecutorID &id)
        : AbstractExecutor(loop, id) {

    }

    template<class T>
    DefaultExecutor<T>::~DefaultExecutor() {
        if (close_cb_) {
            std::invoke(close_cb_);
        }
    }

    template<class T>
    void DefaultExecutor<T>::Dispose(const Runnable &func) {
        close_cb_ = func;
    }

    template<class T>
    bool DefaultExecutor<T>::Process(int weight) {
        const int length = queue_.size_approx();
        int count = std::ceil(length / weight);
        count = count > 1 ? count : 1;

        std::vector<ExecutableType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            if (state_.load() == detail::DefaultExecutorState::kTerminated)
                return false;

            this->OnExecute(std::move(bulk[idx]));
        }

        const size_t rest = queue_.size_approx();
        return rest == 0;
    }
}
