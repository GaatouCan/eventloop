#include "actor/BaseActor.h"

namespace uranus::actor {
    BaseActor::BaseActor(ActorContext *ctx)
        : ctx_(ctx) {

    }

    BaseActor::~BaseActor() = default;

    void BaseActor::OnInitial() {
    }

    void BaseActor::OnStart(const DataAsset *data) {
    }

    void BaseActor::OnTerminate() {
    }
}
