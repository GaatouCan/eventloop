#pragma once

#include "actor/DataAsset.h"

namespace uranus::actor {

    class ACTOR_API CommonPayload : public DataAsset {

    public:
        CommonPayload();
        ~CommonPayload() override;

        [[nodiscard]] virtual int type();
    };
}
