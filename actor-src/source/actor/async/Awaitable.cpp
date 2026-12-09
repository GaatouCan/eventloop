#include "actor/async/Awaitable.h"
#include "actor/AbstractActorShell.h"

namespace uranus::actor::async::detail {
    Promise<void>::Promise()
        : shell_(nullptr) {
    }

    Awaitable<> Promise<void>::get_return_object() {
        return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
    }

    void Promise<void>::unhandled_exception() noexcept {
        ex_ = std::current_exception();
    }

    void Promise<void>::result() {
        if (ex_) [[unlikely]] {
            std::rethrow_exception(ex_);
        }
    }
}
