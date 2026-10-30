#include "actor/coro/Awaitbale.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::detail {
    std::suspend_always AwaitableFrameBase::initial_suspend() noexcept {
        return {};
    }

    std::suspend_always AwaitableFrameBase::final_suspend() noexcept {
        thread_->top_ = caller_;
        return std::suspend_always{};
    }

    void AwaitableFrameBase::unhandled_exception() noexcept {
        exception_ = std::current_exception();
    }

    void AwaitableFrameBase::PushFrame(AwaitableFrameBase *parent) noexcept {
        assert(parent != nullptr);

        thread_ = parent->thread_;
        caller_ = parent;
        thread_->top_ = this;
    }

    AwaitableFrameBase::AwaitableFrameBase()
        : thread_(nullptr),
          caller_(nullptr),
          coro_(nullptr),
          exception_(nullptr),
          cancel_cb_() {
    }

    AwaitableFrameBase::~AwaitableFrameBase() = default;

    AwaitableThread::AwaitableThread(CoroutineActorShell *shell, int64_t id, Awaitable<void> &&task)
        : shell_(shell),
          id_(id),
          pumping_(false) {
        assert(task.frame_ && !task.frame_->coro_.done());

        auto *frame = std::exchange(task.frame_, nullptr);

        frame->thread_ = this;
        bottom_ = frame;
        top_ = frame;
    }

    AwaitableThread::~AwaitableThread() {
        if (bottom_ != nullptr) {
            bottom_->coro_.destroy();
        }
    }

    int64_t AwaitableThread::GetThreadID() const noexcept {
        return id_;
    }

    bool AwaitableThread::IsPumping() const noexcept {
        return pumping_;
    }

    bool AwaitableThread::IsFinished() const noexcept {
        return top_ == nullptr;
    }

    void AwaitableThread::Pump() {
        assert(!pumping_);
        pumping_ = true;

        while (top_ != nullptr) {
            const auto *cur = top_;
            cur->coro_.resume();

            // 栈顶未变化：既没有压入子帧、没有 co_return，也没有在发起函数内同步完成，说明停在 AsyncInitiate 上
            if (top_ == cur) {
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

    void AwaitableThread::PopFrame(const AwaitableFrameBase *frame) {
        assert(frame && frame->thread_ == this && top_ == frame);
        top_ = frame->caller_;
    }
}
