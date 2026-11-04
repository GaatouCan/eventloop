#include "actor/Envelope.h"

namespace uranus::actor {
    Envelope Envelope::FromPackage(const int32_t flag, const int64_t src, PackageUnique &&pkg) {
        Envelope evl;

        evl.type = EnvelopeType::kPackage;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.payload = std::move(pkg);

        return evl;
    }

    Envelope Envelope::FromTimer(const int64_t timer_id, const uint32_t tick) {
        Envelope evl;

        evl.type = EnvelopeType::kTimer;
        evl.source = timer_id;
        evl.extend = tick;

        return evl;
    }

    Envelope Envelope::FromFunctor(absl::AnyInvocable<void()> &&func) {
        Envelope evl;

        evl.type = EnvelopeType::kFunctor;
        evl.payload = std::move(func);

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
        evl.payload = std::move(pkg);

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
        evl.payload = std::move(pkg);

        return evl;
    }
}
