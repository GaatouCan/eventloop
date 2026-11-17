#include "actor/async/Awaitable.h"

namespace uranus::actor::async {
    namespace detail {
        BasePromise::BasePromise()
            : shell_(nullptr),
              continuation_(std::noop_coroutine()) {
        }

        suspend_always BasePromise::initial_suspend() noexcept {
            return {};
        }

        // void BasePromise::unhandled_exception() noexcept {
        //     exception_ = std::current_exception();
        // }
    }
}
