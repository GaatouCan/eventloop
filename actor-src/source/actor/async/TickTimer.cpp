#include "actor/async/TickTimer.h"
#include "actor/async/AsyncActorShell.h"

#include <exception>

namespace uranus::actor::async {
    TickTimer::TickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    TickTimer::~TickTimer() {
        try {
            cancel();
        } catch (...) {
            if (auto *pipeline = shell_->pipeline(); pipeline != nullptr) {
                pipeline->fireException(std::current_exception());
            }
        }
    }

    void TickTimer::cancel() {
        if (id_ < 0)
            return;
        
        auto *temp = shell_->findAsyncOperate(id_);
        id_ = -1;

        if (temp == nullptr)
            return;

        auto *op = dynamic_cast<detail::BaseAsyncWaitOperate *>(temp);
        if (op == nullptr)
            return;

        op->timer_ = nullptr;
        op->cancel(AsyncErrorCode::kOperationCanceled);
    }

    namespace detail {
        BaseAsyncWaitOperate::BaseAsyncWaitOperate(TickTimer *timer)
            : timer_(timer) {
        }

        BaseAsyncWaitOperate::~BaseAsyncWaitOperate() {
        }

        void BaseAsyncWaitOperate::operator()(const uint32_t tick, const error_code ec) {
            this->dispatch(tick, ec);
        }
    }
}
