#pragma once

#include "actor/async/AsyncOperate.h"

#include <functional>
#include <utility>


namespace uranus::actor::async {

    class AsyncActorShell;

    namespace detail {

        template<typename Handler>
        class AsyncWaitOperate;

        class ACTOR_API BaseTickTimer {

            template<typename>
            friend class AsyncWaitOperate;

        public:
            BaseTickTimer() = delete;

            explicit BaseTickTimer(AsyncActorShell *shell);
            virtual ~BaseTickTimer();

            DISABLE_COPY(BaseTickTimer)

            void cancel();

        private:
            AsyncActorShell *const shell_;
            int64_t id_;
        };

        class ACTOR_API BaseAsyncWaitOperate : public AsyncOperate {

            friend class BaseTickTimer;

        public:
            BaseAsyncWaitOperate() = delete;

            explicit BaseAsyncWaitOperate(BaseTickTimer *timer);
            ~BaseAsyncWaitOperate() override;

            void operator()(uint32_t tick, error_code ec);
            virtual void dispatch(uint32_t tick, error_code ec) = 0;

        protected:
            BaseTickTimer *timer_;
        };

        template<typename Handler>
        class AsyncWaitOperate final : public BaseAsyncWaitOperate {
        public:
            AsyncWaitOperate(BaseTickTimer *timer, Handler &&handler);
            ~AsyncWaitOperate() override;

            void cancel(error_code ec) noexcept override;
            void dispatch(uint32_t tick, error_code ec) override;

            [[nodiscard]] bool cancelled() const noexcept override;
            [[nodiscard]] bool completed() const noexcept override;

        private:
            Handler handler_;

            bool cancelled_;
            bool completed_;
        };

        template<typename Handler>
        AsyncWaitOperate<Handler>::AsyncWaitOperate(BaseTickTimer *timer, Handler &&handler)
            : BaseAsyncWaitOperate(timer),
              handler_(std::move(handler)),
              cancelled_(false),
              completed_(false) {
        }

        template<typename Handler>
        AsyncWaitOperate<Handler>::~AsyncWaitOperate() {
        }

        template<typename Handler>
        void AsyncWaitOperate<Handler>::cancel(const error_code ec) noexcept {
            if (completed_)
                return;

            cancelled_ = true;
            this->dispatch(0, ec ? ec : AsyncErrorCode::kOperationCanceled);
        }

        template<typename Handler>
        void AsyncWaitOperate<Handler>::dispatch(uint32_t tick, error_code ec) {
            if (std::exchange(completed_, true))
                return;

            if (auto *timer = std::exchange(timer_, nullptr); timer != nullptr) {
                timer->id_ = -1;
            }

            std::invoke(std::move(handler_), tick, ec);
        }

        template<typename Handler>
        bool AsyncWaitOperate<Handler>::cancelled() const noexcept {
            return cancelled_;
        }

        template<typename Handler>
        bool AsyncWaitOperate<Handler>::completed() const noexcept {
            return completed_;
        }
    }
}
