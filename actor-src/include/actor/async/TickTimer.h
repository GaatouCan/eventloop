#pragma once

#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncObject.h"

#include <concepts>
#include <system_error>
#include <utility>
#include <asio/any_completion_handler.hpp>
#include <asio/any_io_executor.hpp>
#include <asio/bind_allocator.hpp>
#include <asio/dispatch.hpp>
#include <asio/executor_work_guard.hpp>


namespace uranus::actor::async {

    using std::error_code;
    using asio::any_completion_handler;
    using asio::completion_handler_for;
    using asio::completion_token_for;

    template<class Executor = asio::any_io_executor>
    class TickTimer final : public AsyncObject {

        template<class>
        friend class TickTimer;

    public:
        using executor_type = Executor;

        template<class OtherExecutor>
        struct rebind_executor {
            using other = TickTimer<OtherExecutor>;
        };

        explicit TickTimer(AsyncActorShell *shell);
        TickTimer(TickTimer &&other) noexcept;

        template<class OtherExecutor>
        requires std::convertible_to<OtherExecutor, Executor>
        TickTimer(TickTimer<OtherExecutor> &&other);

        [[nodiscard]] executor_type get_executor() const noexcept;

        template<completion_token_for<void(uint32_t, error_code)> CompleteToken = asio::default_completion_token_t<executor_type> >
        auto AsyncWait(int64_t tick, CompleteToken &&token = asio::default_completion_token_t<executor_type>{});

        void Cancel();
        void Dispatch(uint32_t tick, error_code ec);

    private:
        AsyncActorShell *const shell_;

        int64_t id_;
        any_completion_handler<void(uint32_t, error_code)> handler_;
        bool completed_;
    };

    template<class Executor>
    TickTimer<Executor>::TickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1),
          completed_(false) {
    }

    template<class Executor>
    TickTimer<Executor>::TickTimer(TickTimer &&other) noexcept
        : shell_(other.shell_),
          id_(other.id_),
          handler_(std::move(other.handler_)),
          completed_(false) {
    }

    template<class Executor>
    template<class OtherExecutor>
    requires std::convertible_to<OtherExecutor, Executor>
    TickTimer<Executor>::TickTimer(TickTimer<OtherExecutor> &&other)
        : shell_(other.shell_),
          id_(other.id_),
          handler_(std::move(other.handler_)),
          completed_(false) {
    }

    template<class Executor>
    TickTimer<Executor>::executor_type TickTimer<Executor>::get_executor() const noexcept {
        return executor_type{shell_->get_executor()};
    }

    template<class Executor>
    template<completion_token_for<void(unsigned int, error_code)> CompleteToken>
    auto TickTimer<Executor>::AsyncWait(int64_t tick, CompleteToken &&token) {
        auto init = [this](completion_handler_for<void(uint32_t, error_code)> auto handle, const int64_t t) {
            handler_ = std::move(handle);
            id_ = shell_->RegisterAsyncObject(this);
            if (id_ <= -1) {
                this->Dispatch(0, error_code{});
                return;
            }

            shell_->ExpireAfter(t, id_);
        };

        return asio::async_initiate<CompleteToken, void(uint32_t, error_code)>(init, token, tick);
    }

    template<class Executor>
    void TickTimer<Executor>::Cancel() {
        shell_->TakeAsyncObject(id_, false);
        this->Dispatch(0, error_code{});
    }

    template<class Executor>
    void TickTimer<Executor>::Dispatch(uint32_t tick, error_code ec) {
        if (completed_)
            return;

        const auto work = asio::make_work_guard(handler_);
        const auto alloc = asio::get_associated_allocator(handler_, asio::recycling_allocator<void>());
        asio::dispatch(
            work.get_executor(),
            asio::bind_allocator(
                alloc,
                [handler = std::move(handler_), tick = tick, ec = ec]() mutable {
                   std::move(handler)(tick, ec);
                }
            )
        );

        completed_ = true;
    }
}
