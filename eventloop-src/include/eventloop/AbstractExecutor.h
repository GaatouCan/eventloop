#pragma once

#include "eventloop/Executor.h"

#include <memory>
#include <atomic>


namespace uranus::eventloop {

    using std::atomic;
    using std::shared_ptr;
    using std::make_shared;
    using std::enable_shared_from_this;

    class EventLoop;

    template<class T>
    class AbstractExecutor : public Executor, public enable_shared_from_this<AbstractExecutor<T>> {

    public:
        using ElemType = std::remove_cvref_t<T>;

        AbstractExecutor() = delete;

        AbstractExecutor(EventLoop *loop, const ExecutorID &id);
        ~AbstractExecutor() override;

        [[nodiscard]] EventLoop *GetEventLoop() const override { return loop_; }
        [[nodiscard]] ExecutorID GetExecutorID() const override { return id_; }

        virtual void Execute(T &&elem) = 0;

    private:
        EventLoop *const loop_;
        const ExecutorID id_;
    };

    template<class T>
    AbstractExecutor<T>::AbstractExecutor(EventLoop *loop, const ExecutorID &id)
        : loop_(loop),
          id_(id) {
    }

    template<class T>
    AbstractExecutor<T>::~AbstractExecutor() = default;

    template<class Ex>
    concept ExecutorType = requires {
        typename Ex::ElemType;
    } && std::derived_from<Ex, AbstractExecutor<typename Ex::ElemType>>;
}
