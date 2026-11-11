#pragma once

#include "ActorShellOutboundInvoker.h"

#include <common/AttributeMap.h>
#include <common/noncopy.h>

#include <asio/any_io_executor.hpp>
#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>


namespace uranus::actor {

    using common::AttributeMap;
    using asio::any_io_executor;
    using asio::co_spawn;
    using asio::detached;

    class ACTOR_API ActorContext : public virtual AttributeMap, public virtual ActorShellOutboundInvoker {

    public:
        ActorContext();
        ~ActorContext() override;

        DISABLE_COPY_MOVE(ActorContext)

        virtual any_io_executor executor() const = 0;

        template<class Fn>
        void runCoroutine(Fn &&func) const;

        template<class Fn>
        void runInStrand(Fn &&func) const;
    };

    template<class Fn>
    void ActorContext::runCoroutine(Fn &&func) const {
        co_spawn(executor(), std::forward<Fn>(func), detached);
    }

    template<class Fn>
    void ActorContext::runInStrand(Fn &&func) const {
        asio::dispatch(executor(), std::forward<Fn>(func));
    }
}
