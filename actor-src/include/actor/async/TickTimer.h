#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

namespace uranus::actor::async {
    namespace detail {

        class BaseAsyncWaitOperate;

        template<asio::completion_handler_for<void(error_code, uint32_t)> Handler>
        class AsyncWaitOperate;

        class ACTOR_API BaseTickTimer {

            template<asio::completion_handler_for<void(error_code, uint32_t)>>
            friend class AsyncWaitOperate;

        public:
            BaseTickTimer() = delete;

            explicit BaseTickTimer(AsyncActorShell *shell);
            virtual ~BaseTickTimer();

            DISABLE_COPY_MOVE(BaseTickTimer)

            void cancel();

        protected:
            AsyncActorShell *const shell_;
            int64_t id_;
        };

        /***********************************************************************
         * TickTimer 等待操作的公共基类。定时器到期时，入站处理器用操作 ID 找到它，
         * 将到期信封中的 tick 交给对应的完成逻辑。
         **********************************************************************/
        class ACTOR_API BaseAsyncWaitOperate : public AsyncOperate {

            friend class BaseTickTimer;

        public:
            BaseAsyncWaitOperate() = delete;

            explicit BaseAsyncWaitOperate(BaseTickTimer *timer);
            ~BaseAsyncWaitOperate() override;

            void operator()(error_code ec, uint32_t tick);

            // 完成一次等待。成功时 tick 为触发时的时钟计数，取消时传入错误码和 0。
            // 调用用户回调前先分离定时器，忽略已经完成的等待。
            virtual void dispatch(error_code ec, uint32_t tick) = 0;

        protected:
            BaseTickTimer *timer_;
        };

        template<asio::completion_handler_for<void(error_code, uint32_t)> Handler>
        class AsyncWaitOperate final : public BaseAsyncWaitOperate {
        public:
            AsyncWaitOperate(BaseTickTimer *timer, Handler &&handler)
                : BaseAsyncWaitOperate(timer),
                  handler_(std::move(handler)),
                  cancelled_(false),
                  completed_(false) {

            }

            ~AsyncWaitOperate() override = default;

            void cancel(const error_code ec) override {
                if (completed_)
                    return;

                cancelled_ = true;
                this->dispatch(ec ? ec : AsyncErrorCode::kOperationCanceled, 0);
            }

            void detach() override {
                if (auto *timer = std::exchange(timer_, nullptr); timer != nullptr) {
                    timer->id_ = -1;
                }
            }

            void dispatch(error_code ec, uint32_t tick) override {
                if (std::exchange(completed_, true))
                    return;

                detach();
                std::invoke(std::move(handler_), ec, tick);
            }

            [[nodiscard]] bool cancelled() const noexcept override {
                return cancelled_;
            }

            [[nodiscard]] bool completed() const noexcept override {
                return completed_;
            }

        private:
            Handler handler_;

            bool cancelled_;
            bool completed_;
        };
    }

    template<typename Executor = AsyncActorShell::ExecutorAdapter>
    class TickTimer final : public detail::BaseTickTimer {
    public:
        using executor_type = Executor;

        template <typename Other>
        struct rebind_executor
        {
            using other = TickTimer<Other>;
        };

        explicit TickTimer(AsyncActorShell *shell)
            : BaseTickTimer(shell) {

        }

        ~TickTimer() override = default;

        DISABLE_COPY_MOVE(TickTimer)

        [[nodiscard]] executor_type get_executor() const noexcept {
            return executor_type{shell_->get_executor()};
        }

        template<asio::completion_token_for<void(error_code, uint32_t)> CompletionToken = asio::default_completion_token_t<executor_type>>
        auto asyncWait(const uint32_t tick, CompletionToken &&token = asio::default_completion_token_t<executor_type>{}) {
            auto init = [this]<asio::completion_handler_for<void(error_code, uint32_t)> CompletionHandler>(
                CompletionHandler handler,
                const uint32_t t
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOperate<detail::AsyncWaitOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAfter(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(error_code, uint32_t)>(init, token, tick);
        }

        template<asio::completion_token_for<void(error_code, uint32_t)> CompletionToken = asio::default_completion_token_t<executor_type>>
        auto asyncWaitAt(const uint32_t tick, CompletionToken &&token = asio::default_completion_token_t<executor_type>{}) {
            auto init = [this]<asio::completion_handler_for<void(error_code, uint32_t)> CompletionHandler>(
                CompletionHandler handler,
                const uint32_t t
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOperate<detail::AsyncWaitOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAt(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(error_code, uint32_t)>(init, token, tick);
        }
    };
}
