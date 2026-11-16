#include "actor/async/Awaitable.h"

namespace uranus::actor::async {
    namespace detail {
        suspend_always BasePromise::initial_suspend() noexcept {
            return {};
        }

        suspend_always BasePromise::final_suspend() noexcept {
            return {};
        }

        void BasePromise::unhandled_exception() noexcept {
            // TODO:
        }
    }
}
