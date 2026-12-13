#include "actor/Envelope.h"

namespace uranus::actor {
    Envelope Envelope::fromPackage(const int32_t flag, const int64_t src, PackageUnique &&pkg) {
        Envelope evl;

        evl.type = EnvelopeType::kPackage;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.payload = std::move(pkg);

        return evl;
    }


    Envelope Envelope::fromRequest(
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

    Envelope Envelope::fromResponse(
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

    Envelope Envelope::fromRunnable(Runnable &&func) {
        Envelope evl;

        evl.type = EnvelopeType::kRunnable;
        evl.payload = std::move(func);

        return evl;
    }

    Envelope Envelope::fromTimeout(const int64_t tid, const uint32_t tick) {
        Envelope evl;

        evl.type = EnvelopeType::kTimeout;
        evl.extend = tid;
        evl.source = tick;

        return evl;
    }

    Envelope Envelope::fromRepeated(const uint32_t tick) {
        Envelope evl;

        evl.type = EnvelopeType::kRepeated;
        evl.source = tick;

        return evl;
    }

    Envelope Envelope::fromTask(
        const int32_t flag,
        const int64_t src,
        ActorTask &&task
    ) {
        Envelope evl;

        evl.type = EnvelopeType::kActorTask;
        evl.flag = flag;
        evl.source = src;
        evl.extend = 0;
        evl.payload = std::move(task);

        return evl;
    }

    Envelope Envelope::fromDataAsset(
        const int32_t flag,
        const int64_t src,
        const int64_t ext,
        unique_ptr<DataAsset> &&data
    ) {
        Envelope evl;

        evl.type = EnvelopeType::kDataAsset;
        evl.flag = flag;
        evl.source = src;
        evl.extend = ext;
        evl.payload = std::move(data);

        return evl;
    }

    Envelope Envelope::fromAsyncResult(const int64_t oid, unique_ptr<AsyncResult>&& data) {
        Envelope evl;

        evl.type = EnvelopeType::kAsyncResult;
        evl.extend = oid;
        evl.payload = std::move(data);

        return evl;
    }
}
