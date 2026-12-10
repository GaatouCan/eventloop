#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"
#include "actor/async/AsyncOperate.h"

#include <memory>
#include <utility>
#include <absl/container/flat_hash_map.h>


namespace uranus::actor::async {

    using std::unique_ptr;
    using std::make_unique;
    using absl::flat_hash_map;

    class AsyncActorShell;
    class TickTimer;

    namespace detail {

        class BaseAsyncWaitOperate;

        template<asio::completion_handler_for<void(uint32_t, error_code)> Handler>
        class AsyncWaitOperate;
    }

    class ACTOR_API TickTimer final {

        template<asio::completion_handler_for<void(uint32_t, error_code)>>
        friend class detail::AsyncWaitOperate;

    public:
        explicit TickTimer(AsyncActorShell *shell);
        ~TickTimer();

        DISABLE_COPY_MOVE(TickTimer)

        template<asio::completion_token_for<void(uint32_t, error_code)> CompletionToken>
        auto asyncWait(const uint32_t tick, CompletionToken &&token) {
            auto init = [this]<asio::completion_handler_for<void(uint32_t, error_code)> CompletionHandler>(
                CompletionHandler handler,
                const uint32_t t
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOpearte<detail::AsyncWaitOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAfter(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(uint32_t, error_code)>(init, token, tick);
        }

        template<asio::completion_token_for<void(uint32_t, error_code)> CompletionToken>
        auto asyncWaitAt(const uint32_t tick, CompletionToken &&token) {
            auto init = [this]<asio::completion_handler_for<void(uint32_t, error_code)> CompletionHandler>(
                CompletionHandler handler,
                const uint32_t t
            ) {
                assert(id_ < 0);

                const auto id = shell_->createAsyncOpearte<detail::AsyncWaitOperate<CompletionHandler>>(this, std::move(handler));
                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAt(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(uint32_t, error_code)>(init, token, tick);
        }

        void cancel();

    private:
        AsyncActorShell *const shell_;
        int64_t id_;
    };

    namespace detail {

        class ACTOR_API BaseAsyncWaitOperate : public AsyncOperate {

            friend class uranus::actor::async::TickTimer;
            friend class TickTimerService;

        public:
            BaseAsyncWaitOperate() = delete;

            explicit BaseAsyncWaitOperate(TickTimer *timer);
            ~BaseAsyncWaitOperate() override;

            void operator()(uint32_t tick, error_code ec);
            virtual void dispatch(uint32_t tick, error_code ec) = 0;

        protected:
            TickTimer *timer_;
        };

        template<asio::completion_handler_for<void(uint32_t, error_code)> Handler>
        class AsyncWaitOperate final : public BaseAsyncWaitOperate {
        public:
            AsyncWaitOperate(TickTimer *timer, Handler &&handler)
                : BaseAsyncWaitOperate(timer),
                  handler_(std::move(handler)),
                  cancelled_(false),
                  completed_(false) {

            }

            ~AsyncWaitOperate() override = default;

            void cancel(const error_code ec) noexcept override {
                if (completed_)
                    return;

                cancelled_ = true;
                this->dispatch(0, ec ? ec : AsyncErrorCode::kOperationCanceled);
            }

            void detach() override {
                if (auto *timer = std::exchange(timer_, nullptr); timer != nullptr) {
                    timer->id_ = -1;
                }
            }

            void dispatch(uint32_t tick, error_code ec) override {
                if (std::exchange(completed_, true))
                    return;

                detach();
                std::invoke(std::move(handler_), tick, ec);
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
}
