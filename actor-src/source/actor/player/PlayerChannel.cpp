#include "actor/player/PlayerChannel.h"
#include "actor/GameWorld.h"

#include <network/DefaultChannelPipeline.h>


namespace uranus::actor {

    using network::DefaultChannelPipeline;

    PlayerChannel::PlayerChannel(TcpSocket &&socket, GameWorld *world)
        : ServerChannelAdapter(std::move(socket)),
          world_(world) {
        SetPipeline<DefaultChannelPipeline<Package>>(this);
    }

    PlayerChannel::~PlayerChannel() = default;

    ServerModule *PlayerChannel::GetModule(const std::string &name) const {
        return world_->GetModule(name);
    }
}
