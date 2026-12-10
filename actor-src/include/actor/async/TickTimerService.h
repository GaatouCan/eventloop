#pragma once

#include "actor/async/AsyncOperate.h"
#include "actor/async/AsyncActorShell.h"

#include <absl/container/flat_hash_map.h>
#include <asio/execution_context.hpp>
#include <common/IdentAllocator.h>
#include <memory>

namespace uranus::actor::async {

    using absl::flat_hash_map;
    using common::IdentAllocator;
    using std::unique_ptr;
    using std::make_unique;

    class AsyncActorShell;
    class TickTimerService;

    namespace detail {

        template<asio::completion_handler_for<void(uint32_t, error_code)> Handler>
        class AsyncWaitOperate;

        class ACTOR_API BaseTickTimer {

            template<asio::completion_handler_for<void(uint32_t, error_code)>>
            friend class AsyncWaitOperate;

            friend class uranus::actor::async::TickTimerService;

        public:
            BaseTickTimer() = delete;

            explicit BaseTickTimer(AsyncActorShell *shell);
            virtual ~BaseTickTimer();

            DISABLE_COPY(BaseTickTimer)

            void cancel();

        protected:
            AsyncActorShell *const shell_;
            int64_t id_;
        };

        class ACTOR_API BaseAsyncWaitOperate : public AsyncOperate {

            friend class BaseTickTimer;
            friend class uranus::actor::async::TickTimerService;

        public:
            BaseAsyncWaitOperate() = delete;

            explicit BaseAsyncWaitOperate(BaseTickTimer *timer);
            ~BaseAsyncWaitOperate() override;

            void operator()(uint32_t tick, error_code ec);
            virtual void dispatch(uint32_t tick, error_code ec) = 0;

        protected:
            BaseTickTimer *timer_;
        };

        template<asio::completion_handler_for<void(uint32_t, error_code)> Handler>
        class AsyncWaitOperate final : public BaseAsyncWaitOperate {
        public:
            AsyncWaitOperate(BaseTickTimer *timer, Handler &&handler)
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

            void dispatch(uint32_t tick, error_code ec) override {
                if (std::exchange(completed_, true))
                    return;

                if (auto *timer = std::exchange(timer_, nullptr); timer != nullptr) {
                    timer->id_ = -1;
                }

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

    class ACTOR_API TickTimerService final : public execution_context::service {

    public:
        static execution_context::id id;

        explicit TickTimerService(execution_context &owner);
        ~TickTimerService() override;

        template<typename Handler>
        int64_t createOperate(detail::BaseTickTimer *timer, Handler &&handler);

        bool cancel(int64_t id, error_code ec = AsyncErrorCode::kOperationCanceled) noexcept;
        bool onTimeout(int64_t id, uint32_t tick, error_code ec);

    private:
        AsyncActorShell *shell() noexcept;

        void shutdown() override;

    private:
        IdentAllocator<int64_t, false> idAllocator_;
        flat_hash_map<int64_t, unique_ptr<detail::BaseAsyncWaitOperate>> operations_;
    };

    template<typename Handler>
    int64_t TickTimerService::createOperate(detail::BaseTickTimer *timer, Handler &&handler) {
        if (shell()->isTerminated())
            return -1;

        auto op = make_unique<detail::AsyncWaitOperate<Handler>>(timer, std::move(handler));

        const auto id = idAllocator_.acquireID();
        const auto [_, res] = operations_.try_emplace(id, std::move(op));

        return res ? id : -1;
    }
}
