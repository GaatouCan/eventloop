#include "actor/coro/Awaitbale.h"
#include "actor/CoroutineActorShell.h"

#include <spdlog/spdlog.h>

namespace uranus::actor::detail {
    void SuspendAwaiter::await_suspend(coroutine_handle<>) const noexcept {
        auto *thread = frame->thread_;

        // key 重复时该帧不会被登记，也就不会被唤醒，只能随 Dispose 销毁
        if (const auto [iter, inserted] = thread->shell_->frames_.try_emplace(key, frame); !inserted) {
            SPDLOG_ERROR("AwaitableThread[{}] suspend with duplicated key[{}]", thread->GetThreadID(), key);
        }
    }

    AwaitableFrameBase::AwaitableFrameBase()
        : thread_(nullptr),
          caller_(nullptr),
          coro_(nullptr),
          exception_(nullptr) {
    }

    AwaitableFrameBase::~AwaitableFrameBase() = default;

    std::suspend_always AwaitableFrameBase::final_suspend() noexcept {
        // 入口帧没有调用方，弹出后栈顶为空即表示线程结束
        thread_->top_ = caller_;
        return {};
    }

    void AwaitableFrameBase::unhandled_exception() noexcept {
        // 异常随 final_suspend 回到调用方，在其 await_resume 中重新抛出
        exception_ = std::current_exception();
    }
}
