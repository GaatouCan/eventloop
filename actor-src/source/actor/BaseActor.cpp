#include "actor/BaseActor.h"

namespace uranus::actor {
    BaseActor::BaseActor(ActorContext *ctx)
        : ctx_(ctx) {

    }

    BaseActor::~BaseActor() = default;

    void BaseActor::OnInitial(const DataAsset *data) {
    }

    void BaseActor::OnStart() {
    }

    void BaseActor::OnTerminate() {
    }
}
