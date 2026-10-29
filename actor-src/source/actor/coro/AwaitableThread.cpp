#include "actor/coro/AwaitableThread.h"
#include "actor/coro/Awaitbale.h"

#include <cassert>
#include <utility>
#include <spdlog/spdlog.h>

namespace uranus::actor {
    AwaitableThread::AwaitableThread(CoroutineActorShell *shell, const int64_t id, Awaitable<void> &&entry)
        : shell_(shell),
          id_(id),
          bottom_(nullptr),
          top_(nullptr),
          pumping_(false) {
        assert(entry.frame_ && !entry.frame_.done());

        // 接管入口帧的所有权，此后由本线程负责销毁
        const auto handle = std::exchange(entry.frame_, nullptr);
        detail::AwaitableFrameBase &frame = handle.promise();

        frame.thread_ = this;
        bottom_ = &frame;
        top_ = &frame;
    }

    AwaitableThread::~AwaitableThread() {
        if (bottom_ != nullptr)
            bottom_->coro_.destroy();
    }

    int64_t AwaitableThread::GetThreadID() const {
        return id_;
    }

    void AwaitableThread::Pump() {
        assert(!pumping_);
        pumping_ = true;

        while (top_ != nullptr) {
            auto *current = top_;
            current->coro_.resume();

            // 栈顶未变化：既没有压入子帧、没有 co_return，也没有在发起函数内同步完成，说明停在 AsyncInitiate 上
            if (top_ == current) {
                pumping_ = false;
                return;
            }
        }

        pumping_ = false;

        // 入口帧没有调用方接收异常，只能记录日志
        if (bottom_->exception_) {
            try {
                std::rethrow_exception(std::exchange(bottom_->exception_, nullptr));
            } catch (const std::exception &e) {
                SPDLOG_ERROR("AwaitableThread[{}] terminated by exception: {}", id_, e.what());
            } catch (...) {
                SPDLOG_ERROR("AwaitableThread[{}] terminated by unknown exception", id_);
            }
        }
    }

    bool AwaitableThread::IsFinished() const {
        return top_ == nullptr;
    }
}
