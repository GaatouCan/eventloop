#include "actor/async/TickTimer.h"

#include <asio/bind_allocator.hpp>
#include <asio/dispatch.hpp>
#include <asio/executor_work_guard.hpp>

namespace uranus::actor::async::detail {
    BaseTickTimer::BaseTickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    BaseTickTimer::~BaseTickTimer() {
    }

    BaseTickTimerOperate::BaseTickTimerOperate(BaseTickTimer *timer)
        : timer_(timer) {
    }

    BaseTickTimerOperate::~BaseTickTimerOperate() {
    }
}
