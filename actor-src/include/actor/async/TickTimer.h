#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncObject.h"

#include <system_error>
#include <utility>
#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>


namespace uranus::actor::async {

    namespace detail {

        using std::error_code;
        using asio::any_completion_handler;

        class ACTOR_API BaseTickTimer : public AsyncObject {


        public:
            BaseTickTimer() = delete;

            explicit BaseTickTimer(AsyncActorShell *shell);
            ~BaseTickTimer() override;

            DISABLE_COPY_MOVE(BaseTickTimer)

            void Cancel() override;
            void Dispatch(uint32_t tick, error_code ec = {});

        protected:
            AsyncActorShell *const shell_;

            int64_t id_;
            any_completion_handler<void(uint32_t, error_code)> handler_;
            bool completed_;
        };
    }

    using std::error_code;
    using asio::completion_token_for;
    using asio::completion_handler_for;


    template<class Executor = asio::any_io_executor>
    class TickTimer final : public detail::BaseTickTimer {

    public:
        using executor_type = Executor;

        template<class OtherExecutor>
        struct rebind_executor {
            using other = TickTimer<OtherExecutor>;
        };

        explicit TickTimer(AsyncActorShell *shell);

        [[nodiscard]] executor_type get_executor() const noexcept;

        template<completion_token_for<void(uint32_t, error_code)> CompleteToken = asio::default_completion_token_t<executor_type>>
        auto AsyncWaitAfter(int64_t tick, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});

        template<completion_token_for<void(uint32_t, error_code)> CompleteToken = asio::default_completion_token_t<executor_type>>
        auto AsyncWaitAUntil(int64_t tick, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});
    };

    template<class Executor>
    TickTimer<Executor>::TickTimer(AsyncActorShell *shell)
        : BaseTickTimer(shell) {
    }

    template<class Executor>
    TickTimer<Executor>::executor_type TickTimer<Executor>::get_executor() const noexcept {
        return executor_type{shell_->get_executor()};
    }

    template<class Executor>
    template<completion_token_for<void(uint32_t, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWaitAfter(int64_t tick, CompleteToken &&token) {
        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, const int64_t t) mutable {
            completed_ = false;
            handler_ = std::move(handle);
            id_ = shell_->RegisterAsyncObject(this, 1);
            if (id_ <= -1) {
                this->Dispatch(0, AsyncActorShell::ErrorCode::kIdentAllocateFailed);
                return;
            }

            shell_->ExpiresAfter(t, id_);
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }

    template<class Executor>
    template<completion_token_for<void(uint32_t, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWaitAUntil(int64_t tick, CompleteToken &&token) {
        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, const int64_t t) mutable {
            completed_ = false;
            handler_ = std::move(handle);
            id_ = shell_->RegisterAsyncObject(this);
            if (id_ <= -1) {
                this->Dispatch(0, AsyncActorShell::ErrorCode::kIdentAllocateFailed);
                return;
            }

            shell_->ExpiresAt(t, id_);
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }
}
