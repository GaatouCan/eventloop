#pragma once

#include "eventloop/AbstractExecutor.h"
#include "eventloop/internal/ConcurrentQueue.h"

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
    using moodycamel::ConcurrentQueue;
    using MoveOnlyRunnable = move_only_function<void()>;


    template<class T>
    class DefaultExecutor : public AbstractExecutor<T> {

        template<ExecutorType U>
        requires std::derived_from<U, DefaultExecutor<typename U::ElemType>>
        friend class DefaultEventLoop;

    public:
        using super = AbstractExecutor<T>;
        using ElemType = super::ElemType;

        DefaultExecutor() = delete;

        DefaultExecutor(EventLoop *loop, const ExecutorID &id);
        ~DefaultExecutor() override;

        void Execute(ElemType &&elem) override;
        void Dispose(MoveOnlyRunnable &&func);

        void Shutdown() override;

    protected:
        bool Process(int weight) override;

        virtual void HandleElem(ElemType &&elem) = 0;

    private:
        atomic<detail::DefaultExecutorState> state_;
        ConcurrentQueue<ElemType> queue_;

        MoveOnlyRunnable close_cb_;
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
    void DefaultExecutor<T>::Dispose(MoveOnlyRunnable &&func) {
        close_cb_ = std::move(func);
    }

    template<class T>
    bool DefaultExecutor<T>::Process(int weight) {
        const int length = queue_.size_approx();
        const int count = std::ceil(length / weight);

        std::vector<ElemType> bulk;
        bulk.resize(count);

        const size_t num = queue_.try_dequeue_bulk(bulk.begin(), count);
        for (size_t idx = 0; idx < num; idx++) {
            if (state_.load() == detail::DefaultExecutorState::kTerminated)
                return false;

            this->HandleElem(std::move(bulk[idx]));
        }

        const size_t rest = queue_.size_approx();
        return rest == 0;
    }
}
