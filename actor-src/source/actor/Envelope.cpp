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

    Envelope Envelope::FromTimeout(const int64_t id, const uint32_t tick) {
        Envelope evl;

        evl.type = EnvelopeType::kTimeout;
        evl.source = tick;
        evl.extend = id;

        return evl;
    }

    Envelope Envelope::FromRunnable(absl::AnyInvocable<void()> &&func) {
        Envelope evl;

        evl.type = EnvelopeType::kRunnable;
        evl.payload = std::move(func);

        return evl;
    }

    Envelope Envelope::FromRequest(
        const int32_t flag,
        const int64_t src,
        const int64_t sess,
        PackageUnique &&pkg
    ) {
        Envelope evl;

        evl.type = EnvelopeType::kRequest;
        evl.flag = flag;
        evl.source = src;
        evl.extend = sess;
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
