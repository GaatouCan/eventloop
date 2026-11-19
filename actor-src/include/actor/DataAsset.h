#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    class ACTOR_API DataAsset {

    public:
        DataAsset();
        virtual ~DataAsset();

        [[nodiscard]] virtual DataAsset *clone() const = 0;
    };
}

#define ASSERT_DATAASSET_TYPE(type, ptr) \
    assert(dynamic_cast<type *>(ptr) != nullptr);
