#include "actor/Envelope.h"

namespace uranus::actor {
    using std::chrono::milliseconds;

    Envelope Envelope::FromPackage(const int32_t flag, const int64_t src, PackageUnique &&pkg) {
        Envelope evl;

        evl.type = EnvelopeType::kPackage;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.package = std::move(pkg);

        return evl;
    }

    Envelope Envelope::FromTimer(const int32_t timer_id, const steady_clock::time_point tp) {
        Envelope evl;

        evl.type = EnvelopeType::kTimer;
        evl.source = timer_id;
        evl.extend = duration_cast<milliseconds>(tp.time_since_epoch()).count();

        return evl;
    }

    Envelope Envelope::FromRequest(
        const int32_t flag,
        const int64_t src,
        const int64_t session,
        PackageUnique &&pkg
    ) {
        Envelope evl;

        evl.type = EnvelopeType::kRequest;
        evl.flag = flag;
        evl.source = src;
        evl.extend = session;
        evl.package = std::move(pkg);

        return evl;
    }

    Envelope Envelope::FromResponse(
        const int32_t flag,
        const int64_t src,
        const int64_t session,
        PackageUnique &&pkg
    ) {
        Envelope evl;

        evl.type = EnvelopeType::kResponse;
        evl.flag = flag;
        evl.source = src;
        evl.extend = session;
        evl.package = std::move(pkg);

        return evl;
    }
}
