#include "actor/Envelope.h"

namespace uranus::actor {
    using std::chrono::milliseconds;

    Envelope Envelope::FromPackage(const int32_t flag, const int64_t src, PackageUnique &&pkg) {
        Envelope evl;

        evl.type = EnvelopeType::kPackage;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.payload = std::move(pkg);

        return evl;
    }

    Envelope Envelope::FromTimer(const int32_t timer_id, const steady_clock::time_point tp) {
        Envelope evl;

        evl.type = EnvelopeType::kTimer;
        evl.source = timer_id;
        evl.extend = duration_cast<milliseconds>(tp.time_since_epoch()).count();

        return evl;
    }

    // Envelope Envelope::FromActorTask(ActorTask &&task) {
    //     Envelope evl;
    //
    //     evl.type = EnvelopeType::kTask;
    //     evl.flag = 0;
    //     evl.source = 0;
    //     evl.extend = 0;
    //     evl.payload = std::move(task);
    //
    //     return evl;
    // }
}
