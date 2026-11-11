#include "actor/player/PlayerChannel.h"
#include "actor/GameWorld.h"

#include <network/DefaultChannelPipeline.h>


namespace uranus::actor::player {

    using network::DefaultChannelPipeline;

    PlayerChannel::PlayerChannel(TcpSocket &&socket, GameWorld *world)
        : ServerChannelAdapter(std::move(socket)),
          world_(world) {
        setPipeline<DefaultChannelPipeline<Package>>(this);
    }

    PlayerChannel::~PlayerChannel() = default;

    ServerModule *PlayerChannel::getModule(const std::string &name) const {
        return world_->getModule(name);
    }
}
