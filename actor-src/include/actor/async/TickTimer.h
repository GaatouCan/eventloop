#pragma once

#include "actor/async/AsyncActorShell.h"

#include <system_error>
#include <utility>
#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>


namespace uranus::actor::async {

    namespace detail {

        template<class Handler>
        class TickTimerOperate;

        class ACTOR_API BaseTickTimer {

            template<class>
            friend class TickTimerOperate;

        public:
            explicit BaseTickTimer(AsyncActorShell *shell);
            virtual ~BaseTickTimer();

            DISABLE_COPY_MOVE(BaseTickTimer)

        protected:
            AsyncActorShell * const shell_;
            int64_t id_;
        };

        class ACTOR_API BaseTickTimerOperate : public AsyncOperate {
        public:
            explicit BaseTickTimerOperate(BaseTickTimer *timer);
            ~BaseTickTimerOperate() override;

            virtual void Dispatch(uint32_t tick, std::error_code ec) = 0;

        protected:
            BaseTickTimer *timer_;
        };

        template<class Handler>
        class TickTimerOperate : public BaseTickTimerOperate {

        public:
            using handler_type = Handler;

            TickTimerOperate(BaseTickTimer *timer, Handler &&handler);
            ~TickTimerOperate() override;

            void Cancel() override;
            void Dispatch(uint32_t tick, std::error_code ec) override;

        private:
            Handler handler_;
            bool completed_;
        };

        template<class Handler>
        TickTimerOperate<Handler>::TickTimerOperate(BaseTickTimer *timer, Handler &&handler)
            : BaseTickTimerOperate(timer),
              handler_(std::move(handler)),
              completed_(false) {
        }

        template<class Handler>
        TickTimerOperate<Handler>::~TickTimerOperate() {

        }

        template<class Handler>
        void TickTimerOperate<Handler>::Cancel() {
            this->Dispatch(0, AsyncActorShell::ErrorCode::kOperationCanceled);
        }

        template<class Handler>
        void TickTimerOperate<Handler>::Dispatch(uint32_t tick, std::error_code ec) {
            if (std::exchange(completed_, true))
                return;

            if (auto *timer = std::exchange(timer_, nullptr); timer != nullptr) {
                timer->id_ = -1;
            }

            std::invoke(std::move(handler_), tick, ec);
        }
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
        ~TickTimer() override;

        [[nodiscard]] executor_type get_executor() const noexcept;

        void Cancel();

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
    TickTimer<Executor>::~TickTimer() {
        this->Cancel();
    }

    template<class Executor>
    void TickTimer<Executor>::Cancel() {
        if (id_ > 0) {
            if (auto *op = shell_->FindOpearte(id_)) {
                op->Cancel();
            }
        }
    }

    template<class Executor>
    TickTimer<Executor>::executor_type TickTimer<Executor>::get_executor() const noexcept {
        return executor_type{shell_->get_executor()};
    }

    template<class Executor>
    template<completion_token_for<void(uint32_t, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWaitAfter(int64_t tick, CompleteToken &&token) {
        assert(id_ <= 0);

        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, const int64_t t) mutable {
            id_ = shell_->CreateOpearte<detail::TickTimerOperate<decltype(handle)>>(this, std::move(handle));
            shell_->ExpiresAfter(t, id_);
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }

    template<class Executor>
    template<completion_token_for<void(uint32_t, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWaitAUntil(int64_t tick, CompleteToken &&token) {
        assert(id_ <= 0);

        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, const int64_t t) mutable {
            id_ = shell_->CreateOpearte<detail::TickTimerOperate<decltype(handle)>>(this, std::move(handle));
            shell_->ExpiresAt(t, id_);
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }
}
