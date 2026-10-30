#pragma once

namespace uranus::actor {

    template<class T>
    detail::AwaitableFrame<T>::AwaitableFrame()
        : result_() {
    }

    template<class T>
    Awaitable<T> detail::AwaitableFrame<T>::get_return_object() noexcept {
        const auto handle = coroutine_handle<AwaitableFrame>::from_promise(*this);
        coro_ = handle;
        return Awaitable<T>{this};
    }

    template<class T>
    template<class U>
    void detail::AwaitableFrame<T>::return_value(U &&value) {
        result_.emplace(std::forward<U>(value));
    }

    template<class T>
    T detail::AwaitableFrame<T>::Get() {
        if (exception_)
            std::rethrow_exception(exception_);

        return std::move(*result_);
    }

    inline Awaitable<void> detail::AwaitableFrame<void>::get_return_object() noexcept {
        const auto handle = coroutine_handle<AwaitableFrame>::from_promise(*this);
        coro_ = handle;
        return Awaitable<void>{this};
    }

    inline void detail::AwaitableFrame<void>::Get() {
        if (exception_)
            std::rethrow_exception(exception_);
    }

    template<class T>
    Awaitable<T>::Awaitable(detail::AwaitableFrame<T> *frame) noexcept
        : frame_(frame) {
    }

    template<class T>
    Awaitable<T>::Awaitable(Awaitable &&other) noexcept
        : frame_(std::exchange(other.frame_, nullptr)) {
    }

    template<class T>
    Awaitable<T> &Awaitable<T>::operator=(Awaitable &&other) noexcept {
        if (this != &other) {
            if (frame_)
                frame_->coro_.destroy();

            frame_ = std::exchange(other.frame_, nullptr);
        }
        return *this;
    }

    template<class T>
    Awaitable<T>::~Awaitable() {
        // 父帧销毁时会连带析构 co_await 中的临时 Awaitable，从而逐层销毁整条调用栈
        if (frame_) {
            frame_->coro_.destroy();
        }
    }

    template<class T>
    bool Awaitable<T>::await_ready() const noexcept {
        return false;
    }

    template<class T>
    template<class U>
    void Awaitable<T>::await_suspend(coroutine_handle<detail::AwaitableFrame<U>> caller) noexcept {
        assert(frame_ && !frame_->coro_.done());
        frame_->PushFrame(&caller.promise());
    }

    template<class T>
    T Awaitable<T>::await_resume() {
        return frame_->Get();
    }

    template<class R>
    CompletionHandle<R>::CompletionHandle(CoroutineActorShell *shell, const int64_t key) noexcept
        : shell_(shell),
          key_(key) {
    }

    template<class R>
    CoroutineActorShell *CompletionHandle<R>::GetActorShell() const noexcept {
        return shell_;
    }

    template<class R>
    int64_t CompletionHandle<R>::GetFrameKey() const noexcept {
        return key_;
    }

    template<class R>
    void CompletionHandle<R>::Dispatch() const requires std::is_void_v<R> {
        shell_->Dispatch(key_);
    }

    template<class R>
    void CompletionHandle<R>::Cancel() const {
        shell_->CancelOperation(key_);
    }

    template<class R>
    template<class U>
    requires (!std::is_void_v<R> && std::constructible_from<R, U>)
    void CompletionHandle<R>::Dispatch(U &&value) const {
        shell_->Dispatch(key_, R(std::forward<U>(value)));
    }

    template<class R>
    bool CompletionHandle<R>::OnCancel(detail::CancellationFunctor &&func) const {
        return shell_->SetCancelCallback(key_, std::move(func));
    }

    template<class R>
    bool CompletionHandle<R>::OnComplete(detail::CompletionFunctor &&func) const {
        return shell_->SetCompleteCallback(key_, std::move(func));
    }

    namespace detail {
        template<class R, class F, class... Args>
        void BaseAwaitableFrame::Initiate(F &init, Args &... args) {
            auto *shell = thread_->shell_;

            // 先登记再发起：发起函数内同步完成时 Dispatch 能找到该帧
            const int64_t key = shell->EmplaceFrame(this);
            assert(key >= 1);

            try {
                std::invoke(std::move(init), CompletionHandle<R>{shell, key}, std::move(args)...);
            } catch (...) {
                // 尚未完成时由协程异常路径结束；同步 Complete 已取得最终完成权时保留其结果。
                if (shell->RemoveFrame(key, this))
                    throw;
            }
        }
    }
}
