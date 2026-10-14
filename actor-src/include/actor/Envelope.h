#pragma once

#include "Package.h"

#include <functional>
#include <chrono>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;
    using std::chrono::duration_cast;
    using std::chrono::steady_clock;

    enum class EnvelopeType : uint16_t {
        kInvalid    = 0,
        kPackage    = 1,
        kRequest    = 2,
        kResponse   = 3,
        kTimer      = 4,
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

        PackageUnique package;

        static Envelope FromPackage(
            int32_t flag,
            int64_t src,
            PackageUnique &&pkg
        );

        static Envelope FromRequest(
            int32_t flag,
            int64_t src,
            int64_t session,
            PackageUnique &&pkg
        );

        static Envelope FromResponse(
            int32_t flag,
            int64_t src,
            int64_t session,
            PackageUnique &&pkg
        );

        static Envelope FromTimer(int32_t timer_id, steady_clock::time_point tp);
    };
}
