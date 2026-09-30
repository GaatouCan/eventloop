#include "runtime/gateway/PlayerChannel.h"
#include "runtime/gateway/Gateway.h"

#include <actor/GameWorld.h>
#include <network/DefaultChannelPipeline.h>

namespace uranus::runtime {

    using network::DefaultChannelPipeline;

    PlayerChannel::PlayerChannel(TcpSocket &&socket, Gateway *gateway)
        : ServerChannelAdapter(std::move(socket)),
          gateway_(gateway) {
        SetPipeline<DefaultChannelPipeline<Package>>(this);
    }

    PlayerChannel::~PlayerChannel() {
    }

    GameWorld *PlayerChannel::GetWorld() const {
        return gateway_->GetWorld();
    }

    ServerModule *PlayerChannel::GetModule(const std::string &name) const {
        return GetWorld()->GetModule(name);
    }
}
