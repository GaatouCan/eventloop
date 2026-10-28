#pragma once

#include "actor/actor.export.h"

#include <coroutine>
#include <tuple>
#include <common/noncopy.h>

namespace uranus::actor {

    class CoroutineActorShell;
    class AsyncObject;

    class ACTOR_API BaseCompletionHandler {
    public:
        BaseCompletionHandler() = delete;

        BaseCompletionHandler(CoroutineActorShell *shell, AsyncObject *obj);
        virtual ~BaseCompletionHandler();

        DISABLE_COPY_MOVE(BaseCompletionHandler)

    protected:
        CoroutineActorShell *const shell_;
        AsyncObject * const owner_;
        int64_t id_;
    };

    template<class... Signature>
    class CompletionHandler : public BaseCompletionHandler {
    public:
        using ResultType = std::tuple<Signature...>;

        CompletionHandler(CoroutineActorShell *shell, AsyncObject *obj);
        ~CompletionHandler() override;

        [[nodiscard]] bool await_ready() const noexcept;
        void await_suspend(std::coroutine_handle<> handle);
        ResultType await_resume();

        void Dispatch(Signature... args);

    private:
        ResultType result_;
    };

    template<class... Signature>
    CompletionHandler<Signature...>::CompletionHandler(CoroutineActorShell *shell, AsyncObject *obj)
        : BaseCompletionHandler(shell, obj) {
    }

    template<class... Signature>
    CompletionHandler<Signature...>::~CompletionHandler() {
    }

    template<class... Signature>
    bool CompletionHandler<Signature...>::await_ready() const noexcept {
        return false;
    }

    template<class... Signature>
    void CompletionHandler<Signature...>::await_suspend(std::coroutine_handle<> handle) {
        // TODO
    }

    template<class... Signature>
    CompletionHandler<Signature...>::ResultType CompletionHandler<Signature...>::await_resume() {
        return std::move(result_);
    }

    template<class... Signature>
    void CompletionHandler<Signature...>::Dispatch(Signature... args) {
        result_ = std::make_tuple(std::forward<Signature>(args)...);
    }
}
