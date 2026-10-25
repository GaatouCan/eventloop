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

    void BaseActor::OnRequest(int32_t flag, int64_t src, int64_t sess, Package *pkg) {
    }
}
