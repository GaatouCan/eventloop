#pragma once

#include "Package.h"

#include <variant>
#include <absl/functional/any_invocable.h>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using Runnable = absl::AnyInvocable<void()>;
    using std::variant;

    enum class EnvelopeType : uint16_t {
        kInvalid    = 0,
        kPackage    = 1,
        kRequest    = 2,
        kResponse   = 3,
        kRunnable   = 4,
        kTimeout    = 5,
    };

    enum class EnvelopeFlag {
        kFromClient     = 1,
        kFromPlayer     = 1 << 1,
        kFromService    = 1 << 2,
        kToClient       = 1 << 3,
        kToPlayer       = 1 << 4,
        kToService      = 1 << 5,
    };


    struct ACTOR_API Envelope final {

        EnvelopeType type = EnvelopeType::kInvalid;
        int32_t flag = 0;

        int64_t source = 0;
        int64_t extend = 0;
        int64_t tick = -1;

        variant<PackageUnique, Runnable> payload;

        static Envelope FromPackage(
            int32_t flag,
            int64_t src,
            PackageUnique &&pkg
        );

        static Envelope FromRequest(
            int32_t flag,
            int64_t src,
            int64_t sess,
            uint32_t tick,
            PackageUnique &&pkg
        );

        static Envelope FromResponse(
            int32_t flag,
            int64_t src,
            int64_t session,
            uint32_t tick,
            PackageUnique &&pkg
        );

        static Envelope FromTimeout(int64_t id, uint32_t tick);

        static Envelope FromRunnable(Runnable &&func);
    };
}
