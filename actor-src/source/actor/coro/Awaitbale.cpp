#include "actor/coro/Awaitbale.h"

namespace uranus::actor::detail {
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
