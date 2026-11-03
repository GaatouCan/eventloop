#pragma once

#include "actor.export.h"

#include <asio/execution_context.hpp>


namespace uranus::actor::coro {

    class ACTOR_API AsioExecutionContext final : public asio::execution_context {

    public:
        AsioExecutionContext();
        ~AsioExecutionContext();
    };
}
