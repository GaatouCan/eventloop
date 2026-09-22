#pragma once

#include "ActorContext.h"

#include <common/DefaultAttributeMap.h>
#include <memory>

namespace uranus::actor {

    class ACTOR_API ActorShell : public ActorContext,
                                 public DefaultAttributeMap,
                                 public std::enable_shared_from_this<ActorShell> {
    public:

    };
}
