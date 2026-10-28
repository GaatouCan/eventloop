#pragma once

#include "actor/CoroutineActorShell.h"

namespace uranus::actor {

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    ActorAwaitable<void(Args...)>::ActorAwaitable(
        CoroutineActorShell *shell,
        const void *owner,
        Launcher &&launcher,
        Unpacker &&unpacker
    )
        : shell_(shell),
          owner_(owner),
          launcher_(std::move(launcher)),
          unpacker_(std::move(unpacker)),
          id_(-1) {
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    ActorAwaitable<void(Args...)>::~ActorAwaitable() {
        // 协程帧在挂起期间被销毁，撤销登记，防止 shell 恢复已销毁的协程
        if (id_ >= 0) {
            shell_->ReleaseCoroutine(id_);
        }
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    bool ActorAwaitable<void(Args...)>::await_ready() const noexcept {
        return false;
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    void ActorAwaitable<void(Args...)>::await_suspend(std::coroutine_handle<> handle) {
        // 先登记再发起：发起的操作只会以 Envelope 形式异步回到本 shell，不会在这里同步恢复
        id_ = shell_->RegisterCoroutine(owner_, handle, this);
        std::invoke(launcher_, id_);
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    typename ActorAwaitable<void(Args...)>::ResultType ActorAwaitable<void(Args...)>::await_resume() {
        return std::move(result_);
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    void ActorAwaitable<void(Args...)>::OnComplete(Envelope &&evl) {
        id_ = -1;
        result_ = std::invoke(unpacker_, std::move(evl));
    }

    template<class... Args>
    requires ((std::same_as<Args, std::error_code> + ...) == 1 && (std::default_initializable<Args> && ...))
    void ActorAwaitable<void(Args...)>::OnCancel(const std::error_code ec) {
        id_ = -1;
        result_ = ResultType{};
        std::get<std::error_code>(result_) = ec;
    }
}
