#pragma once

#include "actor/actor.export.h"

namespace uranus::actor::coro {

    class CoroutineActorShell;

    class ACTOR_API ActorShellAdapter final {

    public:
        ActorShellAdapter();
        ~ActorShellAdapter();

        ActorShellAdapter(const ActorShellAdapter &rhs) noexcept;
        ActorShellAdapter &operator=(const ActorShellAdapter &rhs) noexcept;

        ActorShellAdapter(ActorShellAdapter &&rhs) noexcept;
        ActorShellAdapter &operator=(ActorShellAdapter &&rhs) noexcept;

        template<class Fn>
        void execute(Fn &&fn) const;

    private:
        CoroutineActorShell * shell_;
    };

    template<class Fn>
    void ActorShellAdapter::execute(Fn &&fn) const {
        // TODO
    }
}
