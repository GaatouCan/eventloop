#pragma once

#include "actor/async/AsyncActorShell.h"

#include <memory>
#include <tuple>


namespace uranus::actor::async {

    using std::weak_ptr;

    namespace detail {
        template<class... Results>
        requires (sizeof...(Results) > 0)
        using CompletionResult = std::conditional_t<sizeof...(Results) == 1,
            std::tuple_element_t<0, std::tuple<Results...>>, std::tuple<Results...>>;
    }

    template<class... Results>
    class CompletionHandler final {

        static_assert((!std::is_reference_v<Results> && ...));

        using Promise = detail::Promise<detail::CompletionResult<Results...>>;
        using CoroutineHandle = coroutine_handle<Promise>;

    public:
        CompletionHandler() = delete;

        explicit CompletionHandler(Promise &promise);

        DISABLE_COPY(CompletionHandler)

        CompletionHandler(CompletionHandler &&rhs) noexcept;
        CompletionHandler &operator=(CompletionHandler &&rhs) noexcept;

        void dispatch(Results... values);

        void operator()(Results... values);

    private:
        weak_ptr<AsyncActorShell> shell_;
        CoroutineHandle handle_;
    };

    template<class... Results>
    CompletionHandler<Results...>::CompletionHandler(Promise &promise)
        : shell_(std::dynamic_pointer_cast<AsyncActorShell>(promise.shell_->shared_from_this())),
          handle_(CoroutineHandle::from_promise(promise)) {
    }

    template<class... Results>
    CompletionHandler<Results...>::CompletionHandler(CompletionHandler &&rhs) noexcept
        : shell_(std::move(rhs.shell_)),
          handle_(std::exchange(rhs.handle_, nullptr)) {
    }

    template<class... Results>
    CompletionHandler<Results...> &CompletionHandler<Results...>::operator=(CompletionHandler &&rhs) noexcept {
        if (this != &rhs) {
            shell_ = std::move(rhs.shell_);
            handle_ = std::exchange(rhs.handle_, nullptr);
        }
        return *this;
    }

    template<class... Results>
    void CompletionHandler<Results...>::dispatch(Results... values) {
        const auto handle = std::exchange(handle_, nullptr);
        if (!handle)
            return;

        const auto shell = shell_.lock();
        if (shell == nullptr)
            return;

        if (shell->inLoopThread()) {
            auto &promise = handle.promise();
            const auto caller = promise.continuation_;

            try {
                if constexpr (sizeof...(Results) == 1) {
                    promise.return_value(std::move(values)...);
                } else {
                    promise.return_value(std::make_tuple<Results...>(std::move(values)...));
                }
            } catch (...) {
                promise.unhandled_exception();
            }

            caller.resume();
            return;
        }

        shell->runInThread([handle, ...values = std::move(values)]() mutable {
            auto &promise = handle.promise();
            const auto caller = promise.continuation_;

            try {
                if constexpr (sizeof...(Results) == 1) {
                    promise.return_value(std::move(values)...);
                } else {
                    promise.return_value(std::make_tuple<Results...>(std::move(values)...));
                }
            } catch (...) {
                promise.unhandled_exception();
            }

            caller.resume();
        });
    }

    template<class ... Results>
    void CompletionHandler<Results...>::operator()(Results... values) {
        this->dispatch(std::forward<Results>(values)...);
    }
}
