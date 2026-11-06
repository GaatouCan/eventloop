#include "actor/async/TickTimer.h"

#include <asio/bind_allocator.hpp>
#include <asio/dispatch.hpp>
#include <asio/executor_work_guard.hpp>

namespace uranus::actor::async::detail {
    BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1),
          completed_(false) {
    }

    BaseTickTimer::~BaseTickTimer() {
        // if (id_ > 0) {
        //     shell_->TakeAsyncObject(id_, 0);
        // }
    }

    void BaseTickTimer::Cancel() {
        if (completed_ || !handler_)
            return;

        shell_->TakeAsyncObject(id_, 0);
        Dispatch(0, AsyncActorShell::ErrorCode::kOperationCanceled);
    }

    void BaseTickTimer::Dispatch(uint32_t tick, error_code ec) {
        if (completed_ || !handler_)
            return;

        const auto work = asio::make_work_guard(handler_);
        const auto alloc = asio::get_associated_allocator(handler_, asio::recycling_allocator<void>());

        completed_ = true;
        asio::dispatch(
            work.get_executor(),
            asio::bind_allocator(
                alloc,
                [handler = std::move(handler_), tick = tick, ec = ec]() mutable {
                   std::move(handler)(tick, ec);
                }
            )
        );
    }
}
