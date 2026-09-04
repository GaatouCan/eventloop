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
            kTerminated,
        };
    }

    using std::move_only_function;
    using std::function;
    using moodycamel::ConcurrentQueue;
    using MoveOnlyRunnable = move_only_function<void()>;
    using Runnable = function<void()>;


    template<class T>
    class DefaultExecutor : public AbstractExecutor {

        template<class Derived>
        requires std::derived_from<Derived, DefaultExecutor<typename Derived::type>>
        friend class DefaultEventLoop;

    public:
        using super = AbstractExecutor;
        using type = std::remove_cvref_t<T>;

        DefaultExecutor() = delete;

        DefaultExecutor(EventLoop *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        void Execute(type &&elem);
        void Dispose(const Runnable &func);

        void Shutdown() override;

    protected:
        bool Process(int weight) override;

        virtual void OnExecute(type &&elem) = 0;

    private:
        atomic<detail::DefaultExecutorState> state_;
        ConcurrentQueue<type> queue_;

        Runnable close_cb_;
    };

    template<class T>
    DefaultExecutor<T>::DefaultExecutor(EventLoop *loop, const ExecutorID &id)
        : super(loop, id) {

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
        const int count = std::ceil(length / weight);

        std::vector<type> bulk;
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
