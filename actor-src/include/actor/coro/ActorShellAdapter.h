#pragma once

#include "actor/actor.export.h"

#include <memory>

namespace uranus::actor::coro {

    using std::shared_ptr;
    using std::weak_ptr;

    class CoroutineActorShell;

    class ACTOR_API ActorShellAdapter final {

    public:
        ActorShellAdapter();
        ~ActorShellAdapter();

        explicit ActorShellAdapter(CoroutineActorShell *shell);

        ActorShellAdapter(const ActorShellAdapter &rhs) noexcept;
        ActorShellAdapter &operator=(const ActorShellAdapter &rhs) noexcept;

        ActorShellAdapter(ActorShellAdapter &&rhs) noexcept;
        ActorShellAdapter &operator=(ActorShellAdapter &&rhs) noexcept;

        bool operator==(const ActorShellAdapter &rhs) const noexcept;

        template<class Fn>
        void execute(Fn &&fn) const;

    private:
        weak_ptr<CoroutineActorShell> shell_;
    };

    template<class Fn>
    void ActorShellAdapter::execute(Fn &&fn) const {
        // TODO
    }
}
