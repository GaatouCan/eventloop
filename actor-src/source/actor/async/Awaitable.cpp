#include "actor/async/AsyncActorShell.h"

namespace uranus::actor::async::detail {
    Promise<void>::Promise() noexcept
        : shell_(nullptr) {
    }

    Awaitable<> Promise<void>::get_return_object() noexcept {
        return Awaitable{coroutine_handle<Promise>::from_promise(*this)};
    }
}
