#include "network/Message.h"

namespace uranus::network {
    Message::Message() = default;
    Message::~Message() = default;

    void Message::CopyTo(Message *dest) const {
        dest->CopyFrom(this);
    }

    void Message::MoveTo(Message *dest) {
        dest->TakeFrom(this);
    }
}
