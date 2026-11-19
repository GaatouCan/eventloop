#include "actor/CommonPayload.h"

namespace uranus::actor {
    CommonPayload::CommonPayload()  = default;
    CommonPayload::~CommonPayload() = default;

    int CommonPayload::type() {
        return -1;
    }
}
