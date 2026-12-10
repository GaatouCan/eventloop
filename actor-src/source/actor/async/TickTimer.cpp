#include "actor/async/TickTimer.h"
#include "actor/async/AsyncActorShell.h"
#include "actor/async/AsyncErrorCode.h"

namespace uranus::actor::async {
    TickTimer::TickTimer(AsyncActorShell *shell)
        : shell_(shell),
          id_(-1) {
    }

    TickTimer::~TickTimer() {
        cancel();
    }

    void TickTimer::cancel() {
        if (id_ < 0)
            return;

        auto &service = asio::use_service<detail::TickTimerService>(*shell_);
        service.cancel(id_);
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

        execution_context::id TickTimerService::id{};

        TickTimerService::TickTimerService(execution_context &owner)
            : service(owner) {
        }

        TickTimerService::~TickTimerService() {
        }

        void TickTimerService::shutdown() {
            decltype(operations_) temp;
            std::swap(operations_, temp);

            for (const auto &op : temp | std::views::values) {
                op->timer_->id_ = -1;
                op->timer_ = nullptr;
            }

            temp.clear();
        }

        bool TickTimerService::cancel(const int64_t oid, const error_code ec) noexcept {
            const auto it = operations_.find(oid);
            if (it == operations_.end())
                return false;

            const auto op = std::move(it->second);
            operations_.erase(it);

            // 只解绑不触发
            if (shell()->isTerminated()) {
                if (auto *timer = std::exchange(op->timer_, nullptr); timer != nullptr) {
                    timer->id_ = -1;
                }
                return true;
            }

            op->cancel(ec);
            shell()->discardOperateID(oid);

            return true;
        }

        bool TickTimerService::onTimeout(const int64_t oid, const uint32_t tick, const error_code ec) {
            if (shell()->isTerminated())
                return false;

            const auto it = operations_.find(oid);
            if (it == operations_.end()) {
                shell()->recycleOperateID(oid);
                return false;
            }

            const auto op = std::move(it->second);
            operations_.erase(it);

            op->dispatch(tick, ec);
            shell()->releaseOperateID(oid);

            return true;
        }

        AsyncActorShell *TickTimerService::shell() noexcept {
            return static_cast<AsyncActorShell *>(&context());
        }
    }
}
