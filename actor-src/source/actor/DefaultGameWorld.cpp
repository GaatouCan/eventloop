#include "actor/DefaultGameWorld.h"

#include <asio/strand.hpp>

namespace uranus::actor {
    DefaultGameWorld::DefaultGameWorld() {
    }

    DefaultGameWorld::~DefaultGameWorld() {
    }

    any_io_executor DefaultGameWorld::executor() {
        return ctx_.get_executor();
    }

    strand<any_io_executor> DefaultGameWorld::getActorStrand() {
        return asio::make_strand(*pool_);
    }
}
