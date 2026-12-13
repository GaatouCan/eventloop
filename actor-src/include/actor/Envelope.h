#pragma once

#include "actor/Package.h"
#include "actor/async/AsyncResult.h"

#include <variant>
#include <absl/functional/any_invocable.h>


namespace uranus::actor {

    class BaseActor;

    using std::unique_ptr;
    using std::variant;
    using absl::AnyInvocable;
    using async::AsyncResult;
    using PackageUnique = Package::PackageUnique;
    using Runnable = AnyInvocable<void()>;
    using ActorTask = AnyInvocable<void(BaseActor *)>;

    enum class EnvelopeType {
        kInvalid        = 0,

        kRunnable       = 1,
        kActorTask      = 2,

        kRepeated       = 3,
        kTimeout        = 4,

        kPackage        = 5,
        kRequest        = 6,
        kResponse       = 7,

        kDataAsset      = 8,
        kAsyncResult    = 9,
    };

    enum class EnvelopeFlag {
        kFromClient     = 1,
        kFromPlayer     = 1 << 1,
        kFromService    = 1 << 2,
        kToClient       = 1 << 3,
        kToPlayer       = 1 << 4,
        kToService      = 1 << 5,
        kFromGameWorld  = 1 << 6,
        kFromModule     = 1 << 7,
    };


    struct ACTOR_API Envelope final {

        EnvelopeType type = EnvelopeType::kInvalid;
        int32_t flag = 0;

        int64_t source = 0;
        int64_t extend = 0;

        variant<Runnable, ActorTask, PackageUnique, unique_ptr<DataAsset>> payload;

        static Envelope fromPackage(
            int32_t flag,
            int64_t src,
            PackageUnique &&pkg
        );

        static Envelope fromRequest(
            int32_t flag,
            int64_t src,
            int64_t sess,
            PackageUnique &&pkg
        );

        static Envelope fromResponse(
            int32_t flag,
            int64_t src,
            int64_t session,
            PackageUnique &&pkg
        );

        static Envelope fromRunnable(Runnable &&func);

        static Envelope fromTimeout(int64_t tid, uint32_t tick);

        static Envelope fromRepeated(uint32_t tick);

        static Envelope fromTask(int32_t flag, int64_t src, ActorTask &&task);

        static Envelope fromDataAsset(
            int32_t flag,
            int64_t src,
            int64_t ext,
            unique_ptr<DataAsset> &&data
        );

        static Envelope fromAsyncResult(int64_t oid, unique_ptr<AsyncResult> &&data);
    };
}
