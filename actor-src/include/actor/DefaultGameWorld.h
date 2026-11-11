#pragma once

#include "GameWorld.h"

#include <memory>
#include <asio/io_context.hpp>
#include <asio/thread_pool.hpp>


namespace uranus::actor {

    using asio::io_context;
    using asio::thread_pool;
    using std::unique_ptr;
    using std::make_unique;

    class ACTOR_API DefaultGameWorld : public virtual GameWorld {

    public:
        DefaultGameWorld();
        ~DefaultGameWorld() override;

        DISABLE_COPY_MOVE(DefaultGameWorld)

        any_io_executor executor() override;
        strand<any_io_executor> getActorStrand() override;

    protected:
        io_context ctx_;
        unique_ptr<thread_pool> pool_;
    };
}
