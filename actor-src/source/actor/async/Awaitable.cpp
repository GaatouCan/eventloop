#include "actor/async/AsyncActorShell.h"

#include <exception>

namespace uranus::actor::async::detail {
    Promise<void>::Promise() noexcept
        : shell_(nullptr) {
    }

    Awaitable<> Promise<void>::get_return_object() noexcept {
        return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
    }

    void Promise<void>::unhandled_exception() noexcept {
        shell_->pipeline()->fireException(std::current_exception());
    }
}
