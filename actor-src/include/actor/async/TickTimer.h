#pragma once

#include "actor/async/AsyncErrorCode.h"
#include "actor/async/TickTimerService.h"
#include "actor/async/AsyncActorShell.h"

#include <utility>


namespace uranus::actor::async {

    class AsyncActorShell;

    class ACTOR_API TickTimer final : public detail::BaseTickTimer {

    public:
        explicit TickTimer(AsyncActorShell *shell);
        ~TickTimer() override;

        template<asio::completion_token_for<void(uint32_t, error_code)> CompletionToken>
        auto asyncWait(const uint32_t tick, CompletionToken &&token) {
            auto init = [this](asio::completion_handler_for<void(uint32_t, error_code)> auto handler, const uint32_t t) {
                assert(id_ < 0);

                auto &service = asio::use_service<TickTimerService>(*shell_);
                const auto id = service.createOperate(this, std::move(handler));

                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAfter(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(uint32_t, error_code)>(init, token, tick);
        }

        template<asio::completion_token_for<void(uint32_t, error_code)> CompletionToken>
        auto asyncWaitAt(const uint32_t tick, CompletionToken &&token) {
            auto init = [this](asio::completion_handler_for<void(uint32_t, error_code)> auto handler, const uint32_t t) {
                assert(id_ < 0);

                auto &service = asio::use_service<TickTimerService>(*shell_);
                const auto id = service.createOperate(this, std::move(handler));

                if (id < 0)
                    throw std::runtime_error("Failed to allocate async operate ident");

                id_ = id;
                shell_->expiresAt(t, id_);
            };

            return asio::async_initiate<CompletionToken, void(uint32_t, error_code)>(init, token, tick);
        }
    };
}
