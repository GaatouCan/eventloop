#pragma once

#include "actor/actor.export.h"

#include <asio/execution_context.hpp>

namespace uranus::actor::async {

    class AsyncActorShell;

    class ACTOR_API RemoteSessionService final : public asio::execution_context::service {

    public:
        static asio::execution_context::id id;

        explicit RemoteSessionService(asio::execution_context &owner);
        ~RemoteSessionService() override;

    private:
        void shutdown() override;

        AsyncActorShell *shell() noexcept;
    };
}
