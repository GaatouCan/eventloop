#include "network/Packet.h"

namespace uranus::network {
    Packet::Packet() = default;
    Packet::~Packet() = default;

    void Packet::CopyTo(Packet *dest) const {
        dest->CopyFrom(this);
    }

    void Packet::MoveTo(Packet *dest) {
        dest->TakeFrom(this);
    }
}
