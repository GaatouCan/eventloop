#include "actor/Envelope.h"

namespace uranus::actor {
    Envelope Envelope::FromPackage(int32_t flag, int64_t src, PackageUnique &&pkg) {
        Envelope evl;

        evl.type = EnvelopeType::kPackage;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.payload = std::move(pkg);

        return evl;
    }

    Envelope Envelope::FromActorTask(ActorTask &&task) {
        Envelope evl;

        evl.type = EnvelopeType::kTask;
        evl.flag = 0;
        evl.source = 0;
        evl.extend = 0;
        evl.payload = std::move(task);

        return evl;
    }
}
