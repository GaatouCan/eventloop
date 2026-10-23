#pragma once

#include "ActorShell.h"
#include "BaseActor.h"

#include <common/IdentAllocator.h>

#include <chrono>
#include <absl/container/flat_hash_map.h>
#include <absl/functional/any_invocable.h>


namespace uranus::actor {

    using absl::flat_hash_map;
    using absl::AnyInvocable;
    using TimePoint = std::chrono::steady_clock::time_point;

    template<ActorType Type>
    class CallbackTimerHandler {

    public:
        using Callback = AnyInvocable<void(Type *, TimePoint)>;

        CallbackTimerHandler();
        virtual ~CallbackTimerHandler();

        DISABLE_COPY_MOVE(CallbackTimerHandler)

    protected:
        int32_t CreateTimer(ActorShell *shell, Callback &&cb, int64_t tick, int32_t rate);
        void CancelTimer(int32_t tid);

        void DispatchTimer(ActorShell *shell, Type *actor, int32_t tid, TimePoint tp);

    private:
        struct RepeatedTimer final {
            int32_t id;
            int32_t rate;
            Callback cb;
        };

        IdentAllocator<int32_t, false> timer_id_alloc_;
        flat_hash_map<int32_t, RepeatedTimer> timer_map_;
    };

    template<ActorType Type>
    CallbackTimerHandler<Type>::CallbackTimerHandler() = default;

    template<ActorType Type>
    CallbackTimerHandler<Type>::~CallbackTimerHandler() = default;

    template<ActorType Type>
    int32_t CallbackTimerHandler<Type>::CreateTimer(ActorShell *shell, Callback &&cb, const int64_t tick, const int32_t rate) {
        const int32_t id = timer_id_alloc_.AcquireID();
        RepeatedTimer timer{
            .id = id,
            .rate = rate,
            .cb = std::move(cb)
        };

        timer_map_.insert_or_assign(id, std::move(timer));
        shell->ExpireAfter(tick, id);

        return id;
    }

    template<ActorType Type>
    void CallbackTimerHandler<Type>::CancelTimer(int32_t tid) {
        timer_map_.erase(tid);
    }

    template<ActorType Type>
    void CallbackTimerHandler<Type>::DispatchTimer(ActorShell *shell, Type *actor, int32_t tid, TimePoint tp) {
        if (const auto it = timer_map_.find(tid); it != timer_map_.end()) {
            auto &timer = it->second;
            std::invoke(timer.cb, actor, tp);

            if (timer.rate >= 0) {
                shell->ExpireAfter(timer.rate, tid);
                return;
            }

            timer_map_.erase(it);
        }

        timer_id_alloc_.RecycleID(tid);
    }
}
