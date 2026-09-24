#pragma once

#include "ActorShell.h"

#include <eventloop/DefaultExecutor.h>
#include <eventloop/DefaultEventLoop.h>
#include <common/DefaultAttributeMap.h>
#include <memory>

namespace uranus::actor {

    using eventloop::DefaultExecutor;
    using eventloop::DefaultEventLoop;
    using eventloop::ExecutorID;
    using std::enable_shared_from_this;
    using std::shared_ptr;

    class ACTOR_API AbstractActorShell : public ActorShell,
                                         public DefaultAttributeMap,
                                         public DefaultExecutor<Envelope>,
                                         public enable_shared_from_this<AbstractActorShell> {

    public:
        AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id);
        ~AbstractActorShell() override;
    };
}
