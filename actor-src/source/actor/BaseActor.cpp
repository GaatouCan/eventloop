#include "actor/BaseActor.h"

namespace uranus::actor {
    BaseActor::BaseActor(ActorContext *ctx)
        : ctx_(ctx),
          enableTick_(false) {
    }

    BaseActor::~BaseActor() = default;

    void BaseActor::onInitial(const DataAsset *data) {
    }

    void BaseActor::onStart() {
    }

    void BaseActor::onTerminate() {
    }

    void BaseActor::onTick(uint32_t tick) noexcept {
    }
}
