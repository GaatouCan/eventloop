#include "network/Message.h"

namespace uranus::network {
    Message::Message() = default;
    Message::~Message() = default;

    void Message::copyTo(Message *dest) const {
        dest->copyFrom(this);
    }

    void Message::moveTo(Message *dest) {
        dest->takeFrom(this);
    }
}
